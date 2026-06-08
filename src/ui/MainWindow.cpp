#include "ui/MainWindow.h"

#include "core/Logger.h"
#include "services/ExportService.h"
#include "services/PlaceValidator.h"
#include "ui/CategoryManagerDialog.h"
#include "ui/LibraryManagerDialog.h"
#include "ui/SettingsDialog.h"
#include "ui_MainWindow.h"

#include <QCheckBox>
#include <QDoubleValidator>
#include <QFileDialog>
#include <QInputDialog>
#include <QJsonDocument>
#include <QKeySequence>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QVariantList>
#include <QWebChannel>
#include <QWebEnginePage>

#include <limits>

namespace DivineMap {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    m_repository.reset(new PlaceRepository(&m_database));
    m_localSearchDebounce.setInterval(300);
    m_localSearchDebounce.setSingleShot(true);
    m_viewportPersistTimer.setInterval(900);
    m_viewportPersistTimer.setSingleShot(true);
    initializeUi();
    initializeDatabase();
    connectSignals();
    loadReferenceData();
    initializeMap();
    refreshAll();
}

MainWindow::~MainWindow() = default;

void MainWindow::initializeUi()
{
    setWindowTitle(QStringLiteral("DivineMap"));
    ui->splitter->setStretchFactor(0, 0);
    ui->splitter->setStretchFactor(1, 1);
    ui->splitter->setStretchFactor(2, 0);
    ui->splitter->setSizes({330, 720, 340});
    ui->placeList->setColumnCount(4);
    ui->placeList->setHorizontalHeaderLabels({
        QString::fromUtf8("名称"),
        QString::fromUtf8("分类"),
        QString::fromUtf8("状态"),
        QString::fromUtf8("更新时间")
    });
    ui->placeList->horizontalHeader()->setStretchLastSection(true);
    ui->placeList->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->placeList->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->candidateList->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->candidateList->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->candidateList->setColumnCount(3);
    ui->candidateList->setHorizontalHeaderLabels({
        QString::fromUtf8("名称"),
        QString::fromUtf8("地址"),
        QString::fromUtf8("坐标")
    });
    ui->candidateList->horizontalHeader()->setStretchLastSection(true);
    ui->viewportOnlyCheck->setChecked(m_settings.showOnlyViewportPlaces());
    ui->longitudeEdit->setValidator(new QDoubleValidator(-180.0, 180.0, 7, ui->longitudeEdit));
    ui->latitudeEdit->setValidator(new QDoubleValidator(-90.0, 90.0, 7, ui->latitudeEdit));
    ui->addManualAction->setShortcut(QKeySequence::New);
    ui->refreshAction->setShortcut(QKeySequence::Refresh);
    ui->settingsAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+,")));
    ui->exportCsvAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+E")));
    populateStatusFilter();
    setDetailMode(DetailMode::Empty);
}

void MainWindow::initializeDatabase()
{
    if (!m_database.open(m_settings.databasePath())) {
        QMessageBox::critical(this, QString::fromUtf8("数据库错误"), m_database.lastError());
        Logger::error(QStringLiteral("Database open failed: %1").arg(m_database.lastError()));
        return;
    }
    if (m_database.status() == Database::OpenStatus::ReadOnlyNewerVersion) {
        QMessageBox::warning(this, QString::fromUtf8("数据库版本不兼容"), m_database.lastError());
    }
}

void MainWindow::initializeMap()
{
    m_mapReady = false;
    if (!m_webChannel) {
        m_webChannel = new QWebChannel(ui->mapView->page());
        m_webChannel->registerObject(QStringLiteral("mapBridge"), &m_mapBridge);
        ui->mapView->page()->setWebChannel(m_webChannel);
    }
    ui->mapView->load(QUrl(QStringLiteral("qrc:/map/index.html")));
    updateCredentialStates();
}

void MainWindow::initializeLoadedMapPage()
{
    QVariantMap options;
    options.insert(QStringLiteral("jsApiKey"), m_settings.amapJsApiKey());
    options.insert(QStringLiteral("jsSecurityCode"), m_settings.amapJsSecurityCode());
    options.insert(QStringLiteral("restoreLastViewport"), m_settings.restoreLastViewport() && m_settings.hasLastViewport());
    options.insert(QStringLiteral("longitude"), m_settings.hasLastViewport() ? m_settings.lastLongitude() : 116.397428);
    options.insert(QStringLiteral("latitude"), m_settings.hasLastViewport() ? m_settings.lastLatitude() : 39.90923);
    options.insert(QStringLiteral("zoom"), m_settings.hasLastViewport() ? m_settings.lastZoom() : m_settings.defaultZoom());
    const QString json = QString::fromUtf8(QJsonDocument::fromVariant(options).toJson(QJsonDocument::Compact));
    runJavaScript(QStringLiteral("window.divineMap.initialize(%1);").arg(json));
}

void MainWindow::connectSignals()
{
    connect(ui->externalSearchButton, &QPushButton::clicked, this, &MainWindow::searchExternalPlaces);
    connect(ui->addCandidateButton, &QPushButton::clicked, this, &MainWindow::addSelectedCandidate);
    connect(ui->addManualAction, &QAction::triggered, this, &MainWindow::addManualPlace);
    connect(ui->addCenterAction, &QAction::triggered, this, &MainWindow::addFromMapCenter);
    connect(ui->exportCsvAction, &QAction::triggered, this, &MainWindow::exportCsv);
    connect(ui->exportJsonAction, &QAction::triggered, this, &MainWindow::exportJson);
    connect(ui->settingsAction, &QAction::triggered, this, &MainWindow::openSettings);
    connect(ui->libraryAction, &QAction::triggered, this, &MainWindow::openLibraries);
    connect(ui->categoryAction, &QAction::triggered, this, &MainWindow::openCategories);
    connect(ui->refreshAction, &QAction::triggered, this, &MainWindow::refreshAll);
    connect(ui->mapView, &QWebEngineView::loadFinished, this, [this](bool ok) {
        if (!ok) {
            onMapError(QStringLiteral("webengine"), QString::fromUtf8("地图页面加载失败。"));
            return;
        }
        initializeLoadedMapPage();
    });
    connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::saveDraft);
    connect(ui->cancelButton, &QPushButton::clicked, this, &MainWindow::cancelEdit);
    connect(ui->editButton, &QPushButton::clicked, this, &MainWindow::editSelectedPlace);
    connect(ui->deleteButton, &QPushButton::clicked, this, &MainWindow::deleteSelectedPlace);
    connect(ui->locateButton, &QPushButton::clicked, this, &MainWindow::locateSelectedPlace);
    connect(ui->adjustButton, &QPushButton::clicked, this, &MainWindow::adjustSelectedPosition);
    connect(ui->refreshAddressButton, &QPushButton::clicked, this, &MainWindow::refreshAddress);
    connect(ui->nameEdit, &QLineEdit::textChanged, this, &MainWindow::updateSaveEnabled);
    connect(ui->longitudeEdit, &QLineEdit::textChanged, this, &MainWindow::updateSaveEnabled);
    connect(ui->latitudeEdit, &QLineEdit::textChanged, this, &MainWindow::updateSaveEnabled);
    connect(ui->libraryEdit, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::updateSaveEnabled);
    connect(ui->categoryEdit, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::updateSaveEnabled);
    connect(ui->statusEdit, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::updateSaveEnabled);
    connect(ui->placeList, &QTableWidget::itemSelectionChanged, this, &MainWindow::onPlaceSelectionChanged);
    connect(ui->candidateList, &QTableWidget::itemSelectionChanged, this, &MainWindow::onCandidateSelectionChanged);
    connect(ui->categoryFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFiltersChanged);
    connect(ui->statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFiltersChanged);
    connect(ui->viewportOnlyCheck, &QCheckBox::toggled, this, &MainWindow::onFiltersChanged);
    connect(ui->localSearchEdit, &QLineEdit::textChanged, &m_localSearchDebounce, QOverload<>::of(&QTimer::start));
    connect(&m_localSearchDebounce, &QTimer::timeout, this, &MainWindow::onFiltersChanged);
    connect(&m_mapBridge, &MapBridge::ready, this, &MainWindow::onMapReady);
    connect(&m_mapBridge, &MapBridge::errorReported, this, &MainWindow::onMapError);
    connect(&m_mapBridge, &MapBridge::placeMarkerClicked, this, &MainWindow::onMarkerClicked);
    connect(&m_mapBridge, &MapBridge::viewportReported, this, &MainWindow::onViewportChanged);
    connect(&m_mapBridge, &MapBridge::pendingPositionChanged, this, &MainWindow::onPendingPositionChanged);
    connect(&m_mapBridge, &MapBridge::mapCenterReceived, this, &MainWindow::onMapCenterReceived);
    connect(&m_amapClient, &AmapServiceClient::searchFinished, this, &MainWindow::onSearchFinished);
    connect(&m_amapClient, &AmapServiceClient::reverseGeocodeFinished, this, &MainWindow::onReverseGeocodeFinished);
    connect(&m_amapClient, &AmapServiceClient::requestFailed, this, &MainWindow::onAmapRequestFailed);
    connect(&m_viewportPersistTimer, &QTimer::timeout, this, [this]() {
        if (m_hasViewport) {
            m_settings.setLastViewport(m_centerLongitude, m_centerLatitude, m_zoom);
        }
    });
}

void MainWindow::loadReferenceData()
{
    m_libraries = m_repository->activeLibraries();
    m_categories = m_repository->activeCategories();
    populateLibraries();
    populateCategories();
}

void MainWindow::refreshAll()
{
    loadReferenceData();
    refreshPlaceListAndMap();
    updateCredentialStates();
}

void MainWindow::refreshPlaceListAndMap()
{
    refreshPlaceList();
    refreshMapMarkers(m_repository->activePlaces(currentMapFilter()));
}

void MainWindow::refreshPlaceList()
{
    m_currentListPlaces = m_repository->activePlaces(currentListFilter());
    ui->placeList->setRowCount(m_currentListPlaces.size());
    for (int row = 0; row < m_currentListPlaces.size(); ++row) {
        const Place& place = m_currentListPlaces.at(row);
        QTableWidgetItem* nameItem = new QTableWidgetItem(place.name);
        nameItem->setData(Qt::UserRole, place.id);
        ui->placeList->setItem(row, 0, nameItem);
        ui->placeList->setItem(row, 1, new QTableWidgetItem(categoryById(place.categoryId).name));
        ui->placeList->setItem(row, 2, new QTableWidgetItem(statusLabel(place.status)));
        ui->placeList->setItem(row, 3, new QTableWidgetItem(place.updatedAt.toLocalTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))));
    }
    ui->emptyListLabel->setVisible(m_currentListPlaces.isEmpty());
}

void MainWindow::refreshMapMarkers(const QList<Place>& places)
{
    if (!m_mapReady) {
        return;
    }
    const QJsonDocument document = QJsonDocument::fromVariant(placesToMapPayload(places));
    runJavaScript(QStringLiteral("window.divineMap.setPlaces(%1);").arg(QString::fromUtf8(document.toJson(QJsonDocument::Compact))));
}

void MainWindow::populateLibraries()
{
    while (QLayoutItem* item = ui->libraryCheckLayout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }
    for (const PlaceLibrary& library : m_libraries) {
        QCheckBox* checkBox = new QCheckBox(library.name, ui->libraryGroup);
        checkBox->setChecked(library.visible);
        checkBox->setProperty("libraryId", library.id);
        checkBox->setStyleSheet(QStringLiteral("QCheckBox { color: %1; }").arg(library.color));
        connect(checkBox, &QCheckBox::toggled, this, [this, library](bool checked) {
            PlaceLibrary updated = library;
            updated.visible = checked;
            m_repository->updateLibrary(updated);
            loadReferenceData();
            refreshPlaceListAndMap();
        });
        ui->libraryCheckLayout->addWidget(checkBox);
    }
    ui->libraryCheckLayout->addStretch(1);
}

void MainWindow::populateCategories()
{
    const int currentCategory = ui->categoryEdit->currentData().toInt();
    ui->categoryEdit->clear();
    ui->categoryFilter->clear();
    ui->categoryFilter->addItem(QString::fromUtf8("全部分类"), 0);
    for (const Category& category : m_categories) {
        ui->categoryEdit->addItem(category.name, category.id);
        ui->categoryFilter->addItem(category.name, category.id);
    }
    if (currentCategory > 0) {
        const int index = ui->categoryEdit->findData(currentCategory);
        if (index >= 0) {
            ui->categoryEdit->setCurrentIndex(index);
        }
    }

    const int currentLibrary = ui->libraryEdit->currentData().toInt();
    ui->libraryEdit->clear();
    for (const PlaceLibrary& library : m_libraries) {
        ui->libraryEdit->addItem(library.name, library.id);
    }
    if (currentLibrary > 0) {
        const int index = ui->libraryEdit->findData(currentLibrary);
        if (index >= 0) {
            ui->libraryEdit->setCurrentIndex(index);
        }
    }
}

void MainWindow::populateStatusFilter()
{
    ui->statusFilter->clear();
    ui->statusFilter->addItem(QString::fromUtf8("全部状态"), QString());
    ui->statusEdit->clear();
    for (const QString& status : statusValues()) {
        ui->statusFilter->addItem(statusLabel(status), status);
        ui->statusEdit->addItem(statusLabel(status), status);
    }
}

void MainWindow::setDetailMode(DetailMode mode)
{
    m_detailMode = mode;
    const bool editing = mode == DetailMode::Edit;
    const bool viewing = mode == DetailMode::View;
    ui->detailStack->setCurrentWidget(mode == DetailMode::Empty ? ui->emptyDetailPage : ui->formPage);
    ui->nameEdit->setReadOnly(!editing);
    ui->addressEdit->setReadOnly(!editing);
    ui->longitudeEdit->setReadOnly(!editing);
    ui->latitudeEdit->setReadOnly(!editing);
    ui->noteEdit->setReadOnly(!editing);
    ui->libraryEdit->setEnabled(editing);
    ui->categoryEdit->setEnabled(editing);
    ui->statusEdit->setEnabled(editing);
    ui->saveButton->setVisible(editing);
    ui->cancelButton->setVisible(editing);
    ui->refreshAddressButton->setVisible(editing);
    ui->editButton->setVisible(viewing);
    ui->deleteButton->setVisible(viewing);
    ui->locateButton->setVisible(viewing);
    ui->adjustButton->setVisible(viewing);
    updateSaveEnabled();
}

void MainWindow::showPlace(const Place& place)
{
    m_currentDraft = place;
    fillFormFromPlace(place);
    setDetailMode(DetailMode::View);
    runJavaScript(QStringLiteral("window.divineMap.clearPendingPlace();"));
}

void MainWindow::showDraft(const Place& place)
{
    m_currentDraft = place;
    fillFormFromPlace(place);
    setDetailMode(DetailMode::Edit);
    runJavaScript(QStringLiteral("window.divineMap.showPendingPlace(%1, %2);")
        .arg(place.longitude, 0, 'f', 7)
        .arg(place.latitude, 0, 'f', 7));
}

void MainWindow::clearDetail()
{
    m_currentDraft = Place();
    ui->nameEdit->clear();
    ui->addressEdit->clear();
    ui->longitudeEdit->clear();
    ui->latitudeEdit->clear();
    ui->noteEdit->clear();
    setDetailMode(DetailMode::Empty);
}

void MainWindow::searchExternalPlaces()
{
    if (!m_settings.hasWebServiceCredentials()) {
        showStatus(QString::fromUtf8("外部搜索不可用：请先配置高德 Web Service Key。"));
        return;
    }
    m_settings.setLastSearchKeyword(ui->externalSearchEdit->text().trimmed());
    m_amapClient.searchKeyword(ui->externalSearchEdit->text(), m_settings.defaultCity());
    showStatus(QString::fromUtf8("正在搜索高德地点..."));
}

void MainWindow::addSelectedCandidate()
{
    const int row = ui->candidateList->currentRow();
    if (row < 0 || row >= m_candidates.size()) {
        return;
    }
    const SearchCandidate& candidate = m_candidates.at(row);
    Place draft;
    draft.name = candidate.name;
    draft.address = candidate.address;
    draft.longitude = candidate.longitude;
    draft.latitude = candidate.latitude;
    draft.provider = candidate.provider;
    draft.providerPoiId = candidate.providerPoiId;
    draft.libraryId = m_repository->defaultLibrary().id;
    draft.categoryId = m_repository->uncategorizedCategory().id;
    draft.status = QStringLiteral("new");
    showDraft(draft);
}

void MainWindow::addManualPlace()
{
    bool ok = false;
    const double longitude = QInputDialog::getDouble(this, QString::fromUtf8("手动添加"), QString::fromUtf8("经度"), m_centerLongitude, -180, 180, 7, &ok);
    if (!ok) {
        return;
    }
    const double latitude = QInputDialog::getDouble(this, QString::fromUtf8("手动添加"), QString::fromUtf8("纬度"), m_centerLatitude, -90, 90, 7, &ok);
    if (!ok) {
        return;
    }
    Place draft;
    draft.name = QString::fromUtf8("新地点");
    draft.longitude = longitude;
    draft.latitude = latitude;
    draft.libraryId = m_repository->defaultLibrary().id;
    draft.categoryId = m_repository->uncategorizedCategory().id;
    draft.status = QStringLiteral("new");
    showDraft(draft);
}

void MainWindow::addFromMapCenter()
{
    runJavaScript(QStringLiteral("window.divineMap.requestCenter();"));
}

void MainWindow::saveDraft()
{
    setDraftFromForm();
    const ValidationResult validation = PlaceValidator::validate(m_currentDraft);
    if (!validation.valid) {
        QMessageBox::warning(this, QString::fromUtf8("无法保存"), validation.messages.join(QLatin1Char('\n')));
        return;
    }
    const DuplicateResult duplicate = m_repository->findDuplicate(m_currentDraft);
    if (duplicate.hasDuplicate()) {
        const DuplicateChoice choice = confirmDuplicate(duplicate);
        if (choice == DuplicateChoice::Cancel) {
            return;
        }
        if (choice == DuplicateChoice::OpenExisting) {
            runJavaScript(QStringLiteral("window.divineMap.clearPendingPlace();"));
            Place existing;
            if (m_repository->findPlace(duplicate.existingPlaceId, &existing)) {
                for (int row = 0; row < ui->placeList->rowCount(); ++row) {
                    QTableWidgetItem* item = ui->placeList->item(row, 0);
                    if (item && item->data(Qt::UserRole).toInt() == duplicate.existingPlaceId) {
                        ui->placeList->selectRow(row);
                        break;
                    }
                }
                showPlace(existing);
                runJavaScript(QStringLiteral("window.divineMap.focusPlace(%1);").arg(existing.id));
            }
            return;
        }
    }
    bool ok = false;
    if (m_currentDraft.id > 0) {
        ok = m_repository->updatePlace(m_currentDraft);
    } else {
        ok = m_repository->createPlace(&m_currentDraft);
    }
    if (!ok) {
        QMessageBox::critical(this, QString::fromUtf8("保存失败"), m_repository->lastError());
        return;
    }
    runJavaScript(QStringLiteral("window.divineMap.clearPendingPlace();"));
    refreshPlaceListAndMap();
    showPlace(m_currentDraft);
    showStatus(QString::fromUtf8("地点已保存。"));
}

void MainWindow::cancelEdit()
{
    runJavaScript(QStringLiteral("window.divineMap.clearPendingPlace();"));
    if (m_currentDraft.id > 0) {
        Place place;
        if (m_repository->findPlace(m_currentDraft.id, &place)) {
            showPlace(place);
            return;
        }
    }
    clearDetail();
}

void MainWindow::editSelectedPlace()
{
    const int id = selectedPlaceId();
    Place place;
    if (id > 0 && m_repository->findPlace(id, &place)) {
        showDraft(place);
    }
}

void MainWindow::deleteSelectedPlace()
{
    const int id = selectedPlaceId();
    if (id <= 0) {
        return;
    }
    if (QMessageBox::question(this, QString::fromUtf8("删除地点"), QString::fromUtf8("确定要删除当前地点吗？")) != QMessageBox::Yes) {
        return;
    }
    if (!m_repository->softDeletePlace(id)) {
        QMessageBox::critical(this, QString::fromUtf8("删除失败"), m_repository->lastError());
        return;
    }
    clearDetail();
    refreshPlaceListAndMap();
}

void MainWindow::locateSelectedPlace()
{
    const int id = selectedPlaceId();
    if (id > 0) {
        runJavaScript(QStringLiteral("window.divineMap.focusPlace(%1);").arg(id));
    }
}

void MainWindow::adjustSelectedPosition()
{
    Place place = formPlace();
    showDraft(place);
}

void MainWindow::refreshAddress()
{
    setDraftFromForm();
    if (!m_settings.hasWebServiceCredentials()) {
        QMessageBox::information(this, QString::fromUtf8("不可用"), QString::fromUtf8("请先配置高德 Web Service Key。"));
        return;
    }
    m_amapClient.reverseGeocode(m_currentDraft.longitude, m_currentDraft.latitude);
}

void MainWindow::exportCsv()
{
    const QString path = QFileDialog::getSaveFileName(this, QString::fromUtf8("导出 CSV"), QStringLiteral("places.csv"), QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty()) {
        return;
    }
    QString error;
    const QString csv = ExportService::csvForPlaces(m_currentListPlaces, m_libraries, m_categories);
    if (!ExportService::writeTextFile(path, csv, &error)) {
        Logger::error(QStringLiteral("CSV export failed: %1").arg(error));
        QMessageBox::critical(this, QString::fromUtf8("导出失败"), error);
        return;
    }
    QMessageBox::information(this, QString::fromUtf8("导出成功"), path);
}

void MainWindow::exportJson()
{
    const QString path = QFileDialog::getSaveFileName(this, QString::fromUtf8("导出 JSON 备份"), QStringLiteral("divinemap-backup.json"), QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    QString error;
    const QJsonObject backup = ExportService::backupJson(m_repository->allActivePlaces(), m_libraries, m_categories, m_database.schemaVersion());
    if (!ExportService::writeJsonFile(path, backup, &error)) {
        Logger::error(QStringLiteral("JSON export failed: %1").arg(error));
        QMessageBox::critical(this, QString::fromUtf8("导出失败"), error);
        return;
    }
    QMessageBox::information(this, QString::fromUtf8("导出成功"), path);
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(&m_settings, &m_amapClient, this);
    if (dialog.exec() == QDialog::Accepted) {
        updateCredentialStates();
        initializeMap();
    }
}

void MainWindow::openLibraries()
{
    LibraryManagerDialog dialog(m_repository.data(), this);
    if (dialog.exec() == QDialog::Accepted) {
        refreshAll();
    }
}

void MainWindow::openCategories()
{
    CategoryManagerDialog dialog(m_repository.data(), this);
    if (dialog.exec() == QDialog::Accepted) {
        refreshAll();
    }
}

void MainWindow::onPlaceSelectionChanged()
{
    const int id = selectedPlaceId();
    Place place;
    if (id > 0 && m_repository->findPlace(id, &place)) {
        showPlace(place);
        runJavaScript(QStringLiteral("window.divineMap.focusPlace(%1);").arg(id));
    }
}

void MainWindow::onCandidateSelectionChanged()
{
    ui->addCandidateButton->setEnabled(ui->candidateList->currentRow() >= 0);
}

void MainWindow::onFiltersChanged()
{
    m_settings.setShowOnlyViewportPlaces(ui->viewportOnlyCheck->isChecked());
    refreshPlaceListAndMap();
}

void MainWindow::onMapReady()
{
    m_mapReady = true;
    refreshPlaceListAndMap();
    showStatus(QString::fromUtf8("地图已就绪。"));
}

void MainWindow::onMapError(const QString& category, const QString& message)
{
    Logger::warning(QStringLiteral("Map error [%1] %2").arg(category, message));
    showStatus(message);
}

void MainWindow::onMarkerClicked(int placeId)
{
    for (int row = 0; row < ui->placeList->rowCount(); ++row) {
        if (ui->placeList->item(row, 0)->data(Qt::UserRole).toInt() == placeId) {
            ui->placeList->selectRow(row);
            return;
        }
    }
    Place place;
    if (m_repository->findPlace(placeId, &place)) {
        showPlace(place);
    }
}

void MainWindow::onViewportChanged(double west, double south, double east, double north, double centerLongitude, double centerLatitude, int zoom)
{
    m_west = west;
    m_south = south;
    m_east = east;
    m_north = north;
    m_centerLongitude = centerLongitude;
    m_centerLatitude = centerLatitude;
    m_zoom = zoom;
    m_hasViewport = true;
    scheduleViewportPersist();
    if (ui->viewportOnlyCheck->isChecked()) {
        refreshPlaceList();
    }
}

void MainWindow::onPendingPositionChanged(double longitude, double latitude)
{
    m_currentDraft.longitude = longitude;
    m_currentDraft.latitude = latitude;
    ui->longitudeEdit->setText(QString::number(longitude, 'f', 7));
    ui->latitudeEdit->setText(QString::number(latitude, 'f', 7));
}

void MainWindow::onMapCenterReceived(double longitude, double latitude)
{
    Place draft;
    draft.name = QString::fromUtf8("地图中心地点");
    draft.longitude = longitude;
    draft.latitude = latitude;
    draft.libraryId = m_repository->defaultLibrary().id;
    draft.categoryId = m_repository->uncategorizedCategory().id;
    draft.status = QStringLiteral("new");
    showDraft(draft);
}

void MainWindow::onSearchFinished(const QList<SearchCandidate>& candidates)
{
    m_candidates = candidates;
    ui->candidateList->setRowCount(candidates.size());
    for (int row = 0; row < candidates.size(); ++row) {
        const SearchCandidate& candidate = candidates.at(row);
        ui->candidateList->setItem(row, 0, new QTableWidgetItem(candidate.name));
        ui->candidateList->setItem(row, 1, new QTableWidgetItem(candidate.address));
        ui->candidateList->setItem(row, 2, new QTableWidgetItem(QStringLiteral("%1,%2").arg(candidate.longitude, 0, 'f', 6).arg(candidate.latitude, 0, 'f', 6)));
    }
    showStatus(candidates.isEmpty() ? QString::fromUtf8("没有搜索结果，请换一个关键词或城市。") : QString::fromUtf8("搜索完成。"));
}

void MainWindow::onReverseGeocodeFinished(const QString& address)
{
    ui->addressEdit->setText(address);
    showStatus(QString::fromUtf8("地址已刷新。"));
}

void MainWindow::onAmapRequestFailed(const QString& category, const QString& message, const QString& details)
{
    Logger::warning(QStringLiteral("AMap request failed [%1] %2 %3").arg(category, message, details));
    QMessageBox::warning(this, QString::fromUtf8("高德服务不可用"), message);
}

void MainWindow::setDraftFromForm()
{
    m_currentDraft = formPlace();
}

void MainWindow::fillFormFromPlace(const Place& place)
{
    ui->nameEdit->setText(place.name);
    ui->addressEdit->setText(place.address);
    ui->longitudeEdit->setText(QString::number(place.longitude, 'f', 7));
    ui->latitudeEdit->setText(QString::number(place.latitude, 'f', 7));
    ui->noteEdit->setPlainText(place.note);
    const int libraryIndex = ui->libraryEdit->findData(place.libraryId);
    if (libraryIndex >= 0) {
        ui->libraryEdit->setCurrentIndex(libraryIndex);
    }
    const int categoryIndex = ui->categoryEdit->findData(place.categoryId);
    if (categoryIndex >= 0) {
        ui->categoryEdit->setCurrentIndex(categoryIndex);
    }
    const int statusIndex = ui->statusEdit->findData(place.status);
    if (statusIndex >= 0) {
        ui->statusEdit->setCurrentIndex(statusIndex);
    }
}

Place MainWindow::formPlace() const
{
    Place place = m_currentDraft;
    place.name = ui->nameEdit->text();
    place.address = ui->addressEdit->text();
    bool longitudeOk = false;
    bool latitudeOk = false;
    place.longitude = ui->longitudeEdit->text().toDouble(&longitudeOk);
    place.latitude = ui->latitudeEdit->text().toDouble(&latitudeOk);
    if (!longitudeOk) {
        place.longitude = std::numeric_limits<double>::quiet_NaN();
    }
    if (!latitudeOk) {
        place.latitude = std::numeric_limits<double>::quiet_NaN();
    }
    place.note = ui->noteEdit->toPlainText();
    place.libraryId = ui->libraryEdit->currentData().toInt();
    place.categoryId = ui->categoryEdit->currentData().toInt();
    place.status = ui->statusEdit->currentData().toString();
    place.coordinateSystem = QStringLiteral("gcj02_amap");
    place.provider = place.provider.isEmpty() ? QStringLiteral("amap") : place.provider;
    return place;
}

int MainWindow::selectedPlaceId() const
{
    const int row = ui->placeList->currentRow();
    if (row < 0 || !ui->placeList->item(row, 0)) {
        return 0;
    }
    return ui->placeList->item(row, 0)->data(Qt::UserRole).toInt();
}

PlaceLibrary MainWindow::libraryById(int id) const
{
    for (const PlaceLibrary& library : m_libraries) {
        if (library.id == id) {
            return library;
        }
    }
    return PlaceLibrary();
}

Category MainWindow::categoryById(int id) const
{
    for (const Category& category : m_categories) {
        if (category.id == id) {
            return category;
        }
    }
    return Category();
}

QList<int> MainWindow::visibleLibraryIds() const
{
    QList<int> ids;
    for (const PlaceLibrary& library : m_libraries) {
        if (library.visible) {
            ids.append(library.id);
        }
    }
    return ids;
}

PlaceFilter MainWindow::currentMapFilter() const
{
    PlaceFilter filter;
    filter.visibleLibraryIds = visibleLibraryIds();
    const int categoryId = ui->categoryFilter->currentData().toInt();
    if (categoryId > 0) {
        filter.categoryId = categoryId;
    }
    filter.status = ui->statusFilter->currentData().toString();
    filter.keyword = ui->localSearchEdit->text();
    return filter;
}

PlaceFilter MainWindow::currentListFilter() const
{
    PlaceFilter filter = currentMapFilter();
    filter.viewportOnly = ui->viewportOnlyCheck->isChecked();
    filter.hasViewport = m_hasViewport;
    filter.west = m_west;
    filter.south = m_south;
    filter.east = m_east;
    filter.north = m_north;
    filter.centerLongitude = m_centerLongitude;
    filter.centerLatitude = m_centerLatitude;
    return filter;
}

QVariantList MainWindow::placesToMapPayload(const QList<Place>& places) const
{
    QVariantList payload;
    for (const Place& place : places) {
        QVariantMap item;
        item.insert(QStringLiteral("id"), place.id);
        item.insert(QStringLiteral("name"), place.name);
        item.insert(QStringLiteral("longitude"), place.longitude);
        item.insert(QStringLiteral("latitude"), place.latitude);
        item.insert(QStringLiteral("color"), libraryById(place.libraryId).color);
        payload.append(item);
    }
    return payload;
}

void MainWindow::runJavaScript(const QString& script)
{
    ui->mapView->page()->runJavaScript(script);
}

void MainWindow::showStatus(const QString& message)
{
    ui->statusbar->showMessage(message, 6000);
}

MainWindow::DuplicateChoice MainWindow::confirmDuplicate(const DuplicateResult& duplicate)
{
    QString message;
    if (duplicate.type == DuplicateType::ProviderPoiId) {
        message = QString::fromUtf8("同一地点库中已有相同高德 POI：%1。仍要保存吗？").arg(duplicate.existingPlaceName);
    } else {
        message = QString::fromUtf8("同一地点库中已有 50 米内的地点：%1。仍要保存吗？").arg(duplicate.existingPlaceName);
    }
    QMessageBox box(this);
    box.setWindowTitle(QString::fromUtf8("可能重复"));
    box.setText(message);
    QPushButton* cancelButton = box.addButton(QString::fromUtf8("取消"), QMessageBox::RejectRole);
    QPushButton* openButton = box.addButton(QString::fromUtf8("打开已有地点"), QMessageBox::ActionRole);
    QPushButton* continueButton = box.addButton(QString::fromUtf8("继续保存"), QMessageBox::AcceptRole);
    box.setDefaultButton(openButton);
    box.exec();
    if (box.clickedButton() == continueButton) {
        return DuplicateChoice::ContinueSave;
    }
    if (box.clickedButton() == openButton) {
        return DuplicateChoice::OpenExisting;
    }
    Q_UNUSED(cancelButton)
    return DuplicateChoice::Cancel;
}

void MainWindow::updateSaveEnabled()
{
    if (!ui || m_detailMode != DetailMode::Edit) {
        return;
    }
    ui->saveButton->setEnabled(PlaceValidator::validate(formPlace()).valid);
}

void MainWindow::updateCredentialStates()
{
    m_amapClient.setWebServiceKey(m_settings.amapWebServiceKey());
    ui->externalSearchButton->setEnabled(m_settings.hasWebServiceCredentials());
    if (!m_settings.hasMapCredentials()) {
        showStatus(QString::fromUtf8("地图不可用：请配置高德 JS API Key 和安全密钥。"));
    }
    if (!m_settings.hasWebServiceCredentials()) {
        ui->candidateList->setRowCount(0);
    }
}

void MainWindow::scheduleViewportPersist()
{
    m_viewportPersistTimer.start();
}

} // namespace DivineMap
