#pragma once

#include <QDateTime>
#include <QList>
#include <QMap>
#include <QMetaType>
#include <QString>
#include <QStringList>

#include <optional>

namespace DivineMap {

struct PlaceLibrary
{
    int id = 0;
    QString name;
    QString color;
    bool visible = true;
    int sortOrder = 0;
    QDateTime createdAt;
    QDateTime updatedAt;
    QDateTime deletedAt;
};

struct Category
{
    int id = 0;
    QString name;
    QString color;
    int sortOrder = 0;
    bool isBuiltin = false;
    QDateTime createdAt;
    QDateTime updatedAt;
    QDateTime deletedAt;
};

struct Place
{
    int id = 0;
    int libraryId = 0;
    int categoryId = 0;
    QString name;
    QString address;
    double longitude = 0.0;
    double latitude = 0.0;
    QString coordinateSystem = QStringLiteral("gcj02_amap");
    QString provider = QStringLiteral("amap");
    QString providerPoiId;
    QString status = QStringLiteral("new");
    QString note;
    QDateTime createdAt;
    QDateTime updatedAt;
    QDateTime deletedAt;
};

struct SearchCandidate
{
    QString name;
    QString address;
    double longitude = 0.0;
    double latitude = 0.0;
    QString provider = QStringLiteral("amap");
    QString providerPoiId;
};

struct PlaceFilter
{
    QList<int> visibleLibraryIds;
    std::optional<int> categoryId;
    QString status;
    QString keyword;
    bool viewportOnly = false;
    bool hasViewport = false;
    double west = 0.0;
    double south = 0.0;
    double east = 0.0;
    double north = 0.0;
    double centerLongitude = 0.0;
    double centerLatitude = 0.0;
};

enum class DuplicateType
{
    None,
    ProviderPoiId,
    NearbyCoordinates
};

struct DuplicateResult
{
    DuplicateType type = DuplicateType::None;
    int existingPlaceId = 0;
    QString existingPlaceName;
    double distanceMeters = 0.0;

    bool hasDuplicate() const { return type != DuplicateType::None; }
};

struct ValidationResult
{
    bool valid = true;
    QStringList messages;

    void addError(const QString& message)
    {
        valid = false;
        messages.append(message);
    }
};

QString defaultLibraryName();
QString uncategorizedCategoryName();
QStringList defaultCategoryNames();
QStringList statusValues();
QString statusLabel(const QString& status);
QDateTime currentUtc();
double distanceMeters(double longitudeA, double latitudeA, double longitudeB, double latitudeB);
QString csvEscape(const QString& value);

} // namespace DivineMap

Q_DECLARE_METATYPE(DivineMap::SearchCandidate)
