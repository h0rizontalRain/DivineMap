# place-data-management Specification

## Purpose
TBD - created by archiving change create-map-poi-app. Update Purpose after archive.
## Requirements
### Requirement: Local SQLite place database
The system SHALL store all user-owned place data in a local SQLite database file and SHALL use one physical database file containing multiple logical place libraries/layers.

#### Scenario: New database initialization
- **WHEN** the application starts with no existing database file
- **THEN** the system creates schema version 1 tables and inserts the default library and default categories

#### Scenario: Existing database opening
- **WHEN** the application starts with an existing supported database
- **THEN** the system opens the database without overwriting existing places, libraries, categories, or settings

### Requirement: Schema versioning and migration
The system SHALL store a schema version in `app_metadata` and SHALL apply database migrations in version order.

#### Scenario: Missing schema version
- **WHEN** `schema_version` is absent from `app_metadata`
- **THEN** the system treats the database as uninitialized and applies the version 1 initialization

#### Scenario: Newer database version
- **WHEN** the database schema version is greater than the application supports
- **THEN** the system prevents writes and shows a clear compatibility warning

### Requirement: Place library management
The system SHALL allow users to manage place libraries/layers with name, color, visibility, sort order, timestamps, and deletion state.

#### Scenario: Create valid library
- **WHEN** the user creates a library with a non-empty unique name and color
- **THEN** the system stores the library and makes it available for place assignment and map filtering

#### Scenario: Reject duplicate library name
- **WHEN** the user saves a library whose trimmed name duplicates another active library
- **THEN** the system rejects the change and explains that library names must be unique

#### Scenario: Delete non-empty library
- **WHEN** the user attempts to delete a library that contains active places
- **THEN** the system refuses deletion and tells the user to move or delete the places first

### Requirement: Category management
The system SHALL maintain global categories shared across all libraries and SHALL always preserve an undeletable "未分类" category.

#### Scenario: Delete used category
- **WHEN** the user deletes a non-built-in category that is assigned to places
- **THEN** the system reassigns those places to "未分类" and marks the category deleted

#### Scenario: Delete uncategorized category
- **WHEN** the user attempts to delete "未分类"
- **THEN** the system refuses deletion

### Requirement: Place fields and validation
The system SHALL require each active place to have a name, library, category, longitude, latitude, coordinate system, provider, status, and timestamps.

#### Scenario: Save valid place
- **WHEN** the user saves a place with valid required fields
- **THEN** the system stores it with `longitude`, `latitude`, `coordinate_system='gcj02_amap'`, `provider='amap'`, `created_at`, and `updated_at`

#### Scenario: Save invalid place
- **WHEN** the user attempts to save a place with an empty trimmed name or invalid coordinates
- **THEN** the system disables saving or rejects the save with a validation message

### Requirement: Place status
The system SHALL support fixed place status values `new`, `planned`, `visited`, `confirmed`, and `discarded`, displaying localized Chinese labels in the UI.

#### Scenario: New place default status
- **WHEN** a new place draft is created
- **THEN** the system sets its status to `new` unless the user selects another status

### Requirement: Soft deletion
The system SHALL soft-delete places by setting `deleted_at` and SHALL exclude soft-deleted records from normal lists, map markers, duplicate checks, and exports.

#### Scenario: Delete place
- **WHEN** the user confirms deleting a place
- **THEN** the system sets `deleted_at` and removes the place from the visible list and map

### Requirement: Duplicate detection
The system SHALL detect possible duplicates within the same active library before saving a new or edited place.

#### Scenario: Same provider POI id
- **WHEN** a place being saved has the same non-empty provider POI id as an active place in the same library
- **THEN** the system shows a strong duplicate warning before saving

#### Scenario: Nearby coordinates
- **WHEN** a place being saved is within 50 meters of an active place in the same library
- **THEN** the system shows a suspected duplicate warning before saving

#### Scenario: User keeps duplicate
- **WHEN** the duplicate warning is shown and the user chooses to continue
- **THEN** the system saves the place

