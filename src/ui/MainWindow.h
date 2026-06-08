#pragma once

#include "core/Database.h"
#include "core/Settings.h"
#include "map/MapBridge.h"
#include "models/PlaceModels.h"
#include "repositories/PlaceRepository.h"
#include "services/AmapServiceClient.h"

#include <QMainWindow>
#include <QScopedPointer>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
class QWebChannel;
QT_END_NAMESPACE

namespace DivineMap {

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void searchExternalPlaces();
    void addSelectedCandidate();
    void addManualPlace();
    void addFromMapCenter();
    void saveDraft();
    void cancelEdit();
    void editSelectedPlace();
    void deleteSelectedPlace();
    void locateSelectedPlace();
    void adjustSelectedPosition();
    void refreshAddress();
    void exportCsv();
    void exportJson();
    void openSettings();
    void openLibraries();
    void openCategories();
    void refreshAll();
    void onPlaceSelectionChanged();
    void onCandidateSelectionChanged();
    void onFiltersChanged();
    void onMapReady();
    void onMapError(const QString& category, const QString& message);
    void onMarkerClicked(int placeId);
    void onViewportChanged(double west, double south, double east, double north, double centerLongitude, double centerLatitude, int zoom);
    void onPendingPositionChanged(double longitude, double latitude);
    void onMapCenterReceived(double longitude, double latitude);
    void onSearchFinished(const QList<DivineMap::SearchCandidate>& candidates);
    void onReverseGeocodeFinished(const QString& address);
    void onAmapRequestFailed(const QString& category, const QString& message, const QString& details);

private:
    enum class DetailMode
    {
        Empty,
        View,
        Edit
    };

    enum class DuplicateChoice
    {
        Cancel,
        OpenExisting,
        ContinueSave
    };

    void initializeUi();
    void initializeDatabase();
    void initializeMap();
    void initializeLoadedMapPage();
    void connectSignals();
    void loadReferenceData();
    void refreshPlaceListAndMap();
    void refreshPlaceList();
    void refreshMapMarkers(const QList<Place>& places);
    void populateLibraries();
    void populateCategories();
    void populateStatusFilter();
    void setDetailMode(DetailMode mode);
    void showPlace(const Place& place);
    void showDraft(const Place& place);
    void clearDetail();
    void setDraftFromForm();
    void fillFormFromPlace(const Place& place);
    Place formPlace() const;
    int selectedPlaceId() const;
    PlaceLibrary libraryById(int id) const;
    Category categoryById(int id) const;
    QList<int> visibleLibraryIds() const;
    PlaceFilter currentMapFilter() const;
    PlaceFilter currentListFilter() const;
    QVariantList placesToMapPayload(const QList<Place>& places) const;
    void runJavaScript(const QString& script);
    void showStatus(const QString& message);
    DuplicateChoice confirmDuplicate(const DuplicateResult& duplicate);
    void updateSaveEnabled();
    void updateCredentialStates();
    void scheduleViewportPersist();

    QScopedPointer<Ui::MainWindow> ui;
    Settings m_settings;
    Database m_database;
    QScopedPointer<PlaceRepository> m_repository;
    AmapServiceClient m_amapClient;
    MapBridge m_mapBridge;
    QWebChannel* m_webChannel = nullptr;
    QList<PlaceLibrary> m_libraries;
    QList<Category> m_categories;
    QList<SearchCandidate> m_candidates;
    QList<Place> m_currentListPlaces;
    Place m_currentDraft;
    DetailMode m_detailMode = DetailMode::Empty;
    bool m_mapReady = false;
    bool m_hasViewport = false;
    double m_west = 0.0;
    double m_south = 0.0;
    double m_east = 0.0;
    double m_north = 0.0;
    double m_centerLongitude = 0.0;
    double m_centerLatitude = 0.0;
    int m_zoom = 12;
    QTimer m_localSearchDebounce;
    QTimer m_viewportPersistTimer;
};

} // namespace DivineMap
