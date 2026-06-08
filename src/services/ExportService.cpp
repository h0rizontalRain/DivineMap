#include "services/ExportService.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTextStream>

namespace DivineMap {

namespace {
QMap<int, QString> libraryNames(const QList<PlaceLibrary>& libraries)
{
    QMap<int, QString> result;
    for (const PlaceLibrary& library : libraries) {
        result.insert(library.id, library.name);
    }
    return result;
}

QMap<int, QString> categoryNames(const QList<Category>& categories)
{
    QMap<int, QString> result;
    for (const Category& category : categories) {
        result.insert(category.id, category.name);
    }
    return result;
}

QString timeToString(const QDateTime& value)
{
    return value.isValid() ? value.toUTC().toString(Qt::ISODate) : QString();
}

QJsonObject libraryToJson(const PlaceLibrary& library)
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), library.id);
    object.insert(QStringLiteral("name"), library.name);
    object.insert(QStringLiteral("color"), library.color);
    object.insert(QStringLiteral("visible"), library.visible);
    object.insert(QStringLiteral("sortOrder"), library.sortOrder);
    object.insert(QStringLiteral("createdAt"), timeToString(library.createdAt));
    object.insert(QStringLiteral("updatedAt"), timeToString(library.updatedAt));
    return object;
}

QJsonObject categoryToJson(const Category& category)
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), category.id);
    object.insert(QStringLiteral("name"), category.name);
    object.insert(QStringLiteral("color"), category.color);
    object.insert(QStringLiteral("sortOrder"), category.sortOrder);
    object.insert(QStringLiteral("isBuiltin"), category.isBuiltin);
    object.insert(QStringLiteral("createdAt"), timeToString(category.createdAt));
    object.insert(QStringLiteral("updatedAt"), timeToString(category.updatedAt));
    return object;
}

QJsonObject placeToJson(const Place& place)
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), place.id);
    object.insert(QStringLiteral("libraryId"), place.libraryId);
    object.insert(QStringLiteral("categoryId"), place.categoryId);
    object.insert(QStringLiteral("name"), place.name);
    object.insert(QStringLiteral("address"), place.address);
    object.insert(QStringLiteral("longitude"), place.longitude);
    object.insert(QStringLiteral("latitude"), place.latitude);
    object.insert(QStringLiteral("coordinateSystem"), place.coordinateSystem);
    object.insert(QStringLiteral("provider"), place.provider);
    object.insert(QStringLiteral("providerPoiId"), place.providerPoiId);
    object.insert(QStringLiteral("status"), place.status);
    object.insert(QStringLiteral("note"), place.note);
    object.insert(QStringLiteral("createdAt"), timeToString(place.createdAt));
    object.insert(QStringLiteral("updatedAt"), timeToString(place.updatedAt));
    return object;
}
}

QString ExportService::csvForPlaces(const QList<Place>& places,
                                    const QList<PlaceLibrary>& libraries,
                                    const QList<Category>& categories)
{
    const QMap<int, QString> librariesById = libraryNames(libraries);
    const QMap<int, QString> categoriesById = categoryNames(categories);
    QString output;
    QTextStream stream(&output);
    stream.setCodec("UTF-8");
    stream << QString::fromUtf8("library,place,address,longitude,latitude,category,status,note,provider,provider_poi_id,created_at,updated_at\n");
    for (const Place& place : places) {
        stream << csvEscape(librariesById.value(place.libraryId)) << ','
               << csvEscape(place.name) << ','
               << csvEscape(place.address) << ','
               << QString::number(place.longitude, 'f', 7) << ','
               << QString::number(place.latitude, 'f', 7) << ','
               << csvEscape(categoriesById.value(place.categoryId)) << ','
               << csvEscape(statusLabel(place.status)) << ','
               << csvEscape(place.note) << ','
               << csvEscape(place.provider) << ','
               << csvEscape(place.providerPoiId) << ','
               << csvEscape(timeToString(place.createdAt)) << ','
               << csvEscape(timeToString(place.updatedAt)) << '\n';
    }
    return output;
}

QJsonObject ExportService::backupJson(const QList<Place>& places,
                                      const QList<PlaceLibrary>& libraries,
                                      const QList<Category>& categories,
                                      int schemaVersion)
{
    QJsonArray libraryArray;
    for (const PlaceLibrary& library : libraries) {
        libraryArray.append(libraryToJson(library));
    }
    QJsonArray categoryArray;
    for (const Category& category : categories) {
        categoryArray.append(categoryToJson(category));
    }
    QJsonArray placeArray;
    for (const Place& place : places) {
        placeArray.append(placeToJson(place));
    }
    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), schemaVersion);
    root.insert(QStringLiteral("exportedAt"), currentUtc().toString(Qt::ISODate));
    root.insert(QStringLiteral("libraries"), libraryArray);
    root.insert(QStringLiteral("categories"), categoryArray);
    root.insert(QStringLiteral("places"), placeArray);
    return root;
}

bool ExportService::writeTextFile(const QString& path, const QString& contents, QString* errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return false;
    }
    QTextStream stream(&file);
    stream.setCodec("UTF-8");
    stream << contents;
    return true;
}

bool ExportService::writeJsonFile(const QString& path, const QJsonObject& object, QString* errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return false;
    }
    file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    return true;
}

} // namespace DivineMap
