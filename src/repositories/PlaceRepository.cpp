#include "repositories/PlaceRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <algorithm>

namespace DivineMap {

PlaceRepository::PlaceRepository(Database* database)
    : m_database(database)
{
}

QString PlaceRepository::lastError() const
{
    return m_lastError;
}

QList<PlaceLibrary> PlaceRepository::activeLibraries() const
{
    QList<PlaceLibrary> result;
    QSqlQuery query(db());
    query.prepare(QStringLiteral("SELECT id, name, color, visible, sort_order, created_at, updated_at, deleted_at "
                                 "FROM place_libraries WHERE deleted_at IS NULL ORDER BY sort_order, name"));
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return result;
    }
    while (query.next()) {
        result.append(readLibrary(query));
    }
    return result;
}

PlaceLibrary PlaceRepository::defaultLibrary() const
{
    const QList<PlaceLibrary> libraries = activeLibraries();
    return libraries.isEmpty() ? PlaceLibrary() : libraries.first();
}

bool PlaceRepository::createLibrary(PlaceLibrary* library)
{
    if (!ensureWritable() || !library) {
        return false;
    }
    library->name = library->name.trimmed();
    if (library->name.isEmpty()) {
        m_lastError = QString::fromUtf8("地点库名称不能为空。");
        return false;
    }
    if (nameExists(QStringLiteral("place_libraries"), library->name)) {
        m_lastError = QString::fromUtf8("地点库名称必须唯一。");
        return false;
    }
    const QString now = nowIso();
    QSqlQuery query(db());
    query.prepare(QStringLiteral("INSERT INTO place_libraries(name, color, visible, sort_order, created_at, updated_at) "
                                 "VALUES(?, ?, ?, ?, ?, ?)"));
    query.addBindValue(library->name);
    query.addBindValue(library->color.isEmpty() ? QStringLiteral("#1f77b4") : library->color);
    query.addBindValue(library->visible ? 1 : 0);
    query.addBindValue(library->sortOrder);
    query.addBindValue(now);
    query.addBindValue(now);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    library->id = query.lastInsertId().toInt();
    library->createdAt = QDateTime::fromString(now, Qt::ISODate);
    library->updatedAt = library->createdAt;
    return true;
}

bool PlaceRepository::updateLibrary(const PlaceLibrary& library)
{
    if (!ensureWritable()) {
        return false;
    }
    const QString name = library.name.trimmed();
    if (name.isEmpty()) {
        m_lastError = QString::fromUtf8("地点库名称不能为空。");
        return false;
    }
    if (nameExists(QStringLiteral("place_libraries"), name, library.id)) {
        m_lastError = QString::fromUtf8("地点库名称必须唯一。");
        return false;
    }
    QSqlQuery query(db());
    query.prepare(QStringLiteral("UPDATE place_libraries SET name=?, color=?, visible=?, sort_order=?, updated_at=? "
                                 "WHERE id=? AND deleted_at IS NULL"));
    query.addBindValue(name);
    query.addBindValue(library.color);
    query.addBindValue(library.visible ? 1 : 0);
    query.addBindValue(library.sortOrder);
    query.addBindValue(nowIso());
    query.addBindValue(library.id);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool PlaceRepository::deleteLibrary(int libraryId)
{
    if (!ensureWritable()) {
        return false;
    }
    if (activePlaceCountForLibrary(libraryId) > 0) {
        m_lastError = QString::fromUtf8("地点库中仍有地点，请先移动或删除这些地点。");
        return false;
    }
    QSqlQuery query(db());
    query.prepare(QStringLiteral("UPDATE place_libraries SET deleted_at=?, updated_at=? WHERE id=? AND deleted_at IS NULL"));
    const QString now = nowIso();
    query.addBindValue(now);
    query.addBindValue(now);
    query.addBindValue(libraryId);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

QList<Category> PlaceRepository::activeCategories() const
{
    QList<Category> result;
    QSqlQuery query(db());
    query.prepare(QStringLiteral("SELECT id, name, color, sort_order, is_builtin, created_at, updated_at, deleted_at "
                                 "FROM categories WHERE deleted_at IS NULL ORDER BY sort_order, name"));
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return result;
    }
    while (query.next()) {
        result.append(readCategory(query));
    }
    return result;
}

Category PlaceRepository::uncategorizedCategory() const
{
    const QList<Category> categories = activeCategories();
    for (const Category& category : categories) {
        if (category.name == uncategorizedCategoryName()) {
            return category;
        }
    }
    return categories.isEmpty() ? Category() : categories.first();
}

bool PlaceRepository::createCategory(Category* category)
{
    if (!ensureWritable() || !category) {
        return false;
    }
    category->name = category->name.trimmed();
    if (category->name.isEmpty()) {
        m_lastError = QString::fromUtf8("分类名称不能为空。");
        return false;
    }
    if (nameExists(QStringLiteral("categories"), category->name)) {
        m_lastError = QString::fromUtf8("分类名称必须唯一。");
        return false;
    }
    const QString now = nowIso();
    QSqlQuery query(db());
    query.prepare(QStringLiteral("INSERT INTO categories(name, color, sort_order, is_builtin, created_at, updated_at) "
                                 "VALUES(?, ?, ?, ?, ?, ?)"));
    query.addBindValue(category->name);
    query.addBindValue(category->color);
    query.addBindValue(category->sortOrder);
    query.addBindValue(category->isBuiltin ? 1 : 0);
    query.addBindValue(now);
    query.addBindValue(now);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    category->id = query.lastInsertId().toInt();
    category->createdAt = QDateTime::fromString(now, Qt::ISODate);
    category->updatedAt = category->createdAt;
    return true;
}

bool PlaceRepository::updateCategory(const Category& category)
{
    if (!ensureWritable()) {
        return false;
    }
    const QString name = category.name.trimmed();
    if (name.isEmpty()) {
        m_lastError = QString::fromUtf8("分类名称不能为空。");
        return false;
    }
    if (nameExists(QStringLiteral("categories"), name, category.id)) {
        m_lastError = QString::fromUtf8("分类名称必须唯一。");
        return false;
    }
    QSqlQuery query(db());
    query.prepare(QStringLiteral("UPDATE categories SET name=?, color=?, sort_order=?, updated_at=? "
                                 "WHERE id=? AND deleted_at IS NULL"));
    query.addBindValue(name);
    query.addBindValue(category.color);
    query.addBindValue(category.sortOrder);
    query.addBindValue(nowIso());
    query.addBindValue(category.id);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool PlaceRepository::deleteCategory(int categoryId)
{
    if (!ensureWritable()) {
        return false;
    }
    Category category;
    for (const Category& candidate : activeCategories()) {
        if (candidate.id == categoryId) {
            category = candidate;
            break;
        }
    }
    if (category.id == 0) {
        m_lastError = QString::fromUtf8("分类不存在。");
        return false;
    }
    if (category.name == uncategorizedCategoryName() || category.isBuiltin) {
        m_lastError = QString::fromUtf8("未分类不能删除。");
        return false;
    }
    const int uncategorizedId = uncategorizedCategoryId();
    if (uncategorizedId == 0) {
        m_lastError = QString::fromUtf8("找不到未分类分类。");
        return false;
    }
    QSqlDatabase database = db();
    if (!database.transaction()) {
        m_lastError = database.lastError().text();
        return false;
    }
    const QString now = nowIso();
    QSqlQuery moveQuery(database);
    moveQuery.prepare(QStringLiteral("UPDATE places SET category_id=?, updated_at=? WHERE category_id=? AND deleted_at IS NULL"));
    moveQuery.addBindValue(uncategorizedId);
    moveQuery.addBindValue(now);
    moveQuery.addBindValue(categoryId);
    if (!moveQuery.exec()) {
        m_lastError = moveQuery.lastError().text();
        database.rollback();
        return false;
    }
    QSqlQuery deleteQuery(database);
    deleteQuery.prepare(QStringLiteral("UPDATE categories SET deleted_at=?, updated_at=? WHERE id=? AND deleted_at IS NULL"));
    deleteQuery.addBindValue(now);
    deleteQuery.addBindValue(now);
    deleteQuery.addBindValue(categoryId);
    if (!deleteQuery.exec()) {
        m_lastError = deleteQuery.lastError().text();
        database.rollback();
        return false;
    }
    if (!database.commit()) {
        m_lastError = database.lastError().text();
        return false;
    }
    return true;
}

QList<Place> PlaceRepository::activePlaces(const PlaceFilter& filter) const
{
    QList<Place> result;
    QString sql = QStringLiteral("SELECT id, library_id, category_id, name, address, longitude, latitude, "
                                 "coordinate_system, provider, provider_poi_id, status, note, created_at, updated_at, deleted_at "
                                 "FROM places WHERE deleted_at IS NULL");
    QVariantList values;
    if (!filter.visibleLibraryIds.isEmpty()) {
        QStringList placeholders;
        for (int id : filter.visibleLibraryIds) {
            placeholders.append(QStringLiteral("?"));
            values.append(id);
        }
        sql += QStringLiteral(" AND library_id IN (%1)").arg(placeholders.join(QLatin1Char(',')));
    }
    if (filter.categoryId.has_value()) {
        sql += QStringLiteral(" AND category_id=?");
        values.append(*filter.categoryId);
    }
    if (!filter.status.trimmed().isEmpty()) {
        sql += QStringLiteral(" AND status=?");
        values.append(filter.status.trimmed());
    }
    if (!filter.keyword.trimmed().isEmpty()) {
        sql += QStringLiteral(" AND (name LIKE ? OR address LIKE ? OR note LIKE ?)");
        const QString pattern = QStringLiteral("%%1%").arg(filter.keyword.trimmed());
        values.append(pattern);
        values.append(pattern);
        values.append(pattern);
    }
    if (filter.viewportOnly && filter.hasViewport) {
        sql += QStringLiteral(" AND longitude BETWEEN ? AND ? AND latitude BETWEEN ? AND ?");
        values.append(qMin(filter.west, filter.east));
        values.append(qMax(filter.west, filter.east));
        values.append(qMin(filter.south, filter.north));
        values.append(qMax(filter.south, filter.north));
    }
    sql += QStringLiteral(" ORDER BY updated_at DESC, id DESC");

    QSqlQuery query(db());
    query.prepare(sql);
    for (const QVariant& value : values) {
        query.addBindValue(value);
    }
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return result;
    }
    while (query.next()) {
        result.append(readPlace(query));
    }
    if (filter.viewportOnly && filter.hasViewport) {
        std::sort(result.begin(), result.end(), [&filter](const Place& a, const Place& b) {
            const double distanceA = distanceMeters(filter.centerLongitude, filter.centerLatitude, a.longitude, a.latitude);
            const double distanceB = distanceMeters(filter.centerLongitude, filter.centerLatitude, b.longitude, b.latitude);
            if (!qFuzzyCompare(distanceA, distanceB)) {
                return distanceA < distanceB;
            }
            return a.updatedAt > b.updatedAt;
        });
    }
    return result;
}

QList<Place> PlaceRepository::allActivePlaces() const
{
    return activePlaces(PlaceFilter());
}

bool PlaceRepository::findPlace(int id, Place* place) const
{
    if (!place) {
        return false;
    }
    QSqlQuery query(db());
    query.prepare(QStringLiteral("SELECT id, library_id, category_id, name, address, longitude, latitude, "
                                 "coordinate_system, provider, provider_poi_id, status, note, created_at, updated_at, deleted_at "
                                 "FROM places WHERE id=? AND deleted_at IS NULL"));
    query.addBindValue(id);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        return false;
    }
    *place = readPlace(query);
    return true;
}

bool PlaceRepository::createPlace(Place* place)
{
    if (!ensureWritable() || !place) {
        return false;
    }
    const QString now = nowIso();
    place->createdAt = QDateTime::fromString(now, Qt::ISODate);
    place->updatedAt = place->createdAt;
    QSqlQuery query(db());
    query.prepare(QStringLiteral("INSERT INTO places(library_id, category_id, name, address, longitude, latitude, "
                                 "coordinate_system, provider, provider_poi_id, status, note, created_at, updated_at) "
                                 "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    bindPlace(&query, *place, false);
    query.addBindValue(now);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    place->id = query.lastInsertId().toInt();
    return true;
}

bool PlaceRepository::updatePlace(const Place& place)
{
    if (!ensureWritable()) {
        return false;
    }
    QSqlQuery query(db());
    query.prepare(QStringLiteral("UPDATE places SET library_id=?, category_id=?, name=?, address=?, longitude=?, latitude=?, "
                                 "coordinate_system=?, provider=?, provider_poi_id=?, status=?, note=?, updated_at=? "
                                 "WHERE id=? AND deleted_at IS NULL"));
    bindPlace(&query, place, true);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool PlaceRepository::softDeletePlace(int id)
{
    if (!ensureWritable()) {
        return false;
    }
    const QString now = nowIso();
    QSqlQuery query(db());
    query.prepare(QStringLiteral("UPDATE places SET deleted_at=?, updated_at=? WHERE id=? AND deleted_at IS NULL"));
    query.addBindValue(now);
    query.addBindValue(now);
    query.addBindValue(id);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

DuplicateResult PlaceRepository::findDuplicate(const Place& place) const
{
    DuplicateResult result;
    if (!place.providerPoiId.trimmed().isEmpty()) {
        QSqlQuery query(db());
        query.prepare(QStringLiteral("SELECT id, name FROM places WHERE deleted_at IS NULL AND library_id=? "
                                     "AND id<>? AND provider=? AND provider_poi_id=? LIMIT 1"));
        query.addBindValue(place.libraryId);
        query.addBindValue(place.id);
        query.addBindValue(place.provider);
        query.addBindValue(place.providerPoiId.trimmed());
        if (!query.exec()) {
            m_lastError = query.lastError().text();
            return result;
        }
        if (query.next()) {
            result.type = DuplicateType::ProviderPoiId;
            result.existingPlaceId = query.value(0).toInt();
            result.existingPlaceName = query.value(1).toString();
            return result;
        }
    }

    QSqlQuery nearbyQuery(db());
    nearbyQuery.prepare(QStringLiteral("SELECT id, name, longitude, latitude FROM places "
                                       "WHERE deleted_at IS NULL AND library_id=? AND id<>?"));
    nearbyQuery.addBindValue(place.libraryId);
    nearbyQuery.addBindValue(place.id);
    if (!nearbyQuery.exec()) {
        m_lastError = nearbyQuery.lastError().text();
        return result;
    }
    while (nearbyQuery.next()) {
        const double distance = distanceMeters(
            place.longitude,
            place.latitude,
            nearbyQuery.value(2).toDouble(),
            nearbyQuery.value(3).toDouble());
        if (distance <= 50.0) {
            result.type = DuplicateType::NearbyCoordinates;
            result.existingPlaceId = nearbyQuery.value(0).toInt();
            result.existingPlaceName = nearbyQuery.value(1).toString();
            result.distanceMeters = distance;
            return result;
        }
    }
    return result;
}

QSqlDatabase PlaceRepository::db() const
{
    return m_database ? m_database->connection() : QSqlDatabase();
}

bool PlaceRepository::ensureWritable() const
{
    if (!m_database || !m_database->isWritable()) {
        m_lastError = QString::fromUtf8("数据库不可写。");
        return false;
    }
    return true;
}

bool PlaceRepository::nameExists(const QString& tableName, const QString& name, int excludingId) const
{
    QSqlQuery query(db());
    query.prepare(QStringLiteral("SELECT id FROM %1 WHERE deleted_at IS NULL AND name=? AND id<>? LIMIT 1").arg(tableName));
    query.addBindValue(name.trimmed());
    query.addBindValue(excludingId);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return true;
    }
    return query.next();
}

int PlaceRepository::activePlaceCountForLibrary(int libraryId) const
{
    QSqlQuery query(db());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM places WHERE library_id=? AND deleted_at IS NULL"));
    query.addBindValue(libraryId);
    if (!query.exec() || !query.next()) {
        m_lastError = query.lastError().text();
        return 0;
    }
    return query.value(0).toInt();
}

int PlaceRepository::uncategorizedCategoryId() const
{
    QSqlQuery query(db());
    query.prepare(QStringLiteral("SELECT id FROM categories WHERE deleted_at IS NULL AND name=? LIMIT 1"));
    query.addBindValue(uncategorizedCategoryName());
    if (!query.exec() || !query.next()) {
        return 0;
    }
    return query.value(0).toInt();
}

QString PlaceRepository::nowIso() const
{
    return currentUtc().toString(Qt::ISODate);
}

PlaceLibrary PlaceRepository::readLibrary(const QSqlQuery& query)
{
    PlaceLibrary library;
    library.id = query.value(0).toInt();
    library.name = query.value(1).toString();
    library.color = query.value(2).toString();
    library.visible = query.value(3).toInt() != 0;
    library.sortOrder = query.value(4).toInt();
    library.createdAt = QDateTime::fromString(query.value(5).toString(), Qt::ISODate);
    library.updatedAt = QDateTime::fromString(query.value(6).toString(), Qt::ISODate);
    library.deletedAt = QDateTime::fromString(query.value(7).toString(), Qt::ISODate);
    return library;
}

Category PlaceRepository::readCategory(const QSqlQuery& query)
{
    Category category;
    category.id = query.value(0).toInt();
    category.name = query.value(1).toString();
    category.color = query.value(2).toString();
    category.sortOrder = query.value(3).toInt();
    category.isBuiltin = query.value(4).toInt() != 0;
    category.createdAt = QDateTime::fromString(query.value(5).toString(), Qt::ISODate);
    category.updatedAt = QDateTime::fromString(query.value(6).toString(), Qt::ISODate);
    category.deletedAt = QDateTime::fromString(query.value(7).toString(), Qt::ISODate);
    return category;
}

Place PlaceRepository::readPlace(const QSqlQuery& query)
{
    Place place;
    place.id = query.value(0).toInt();
    place.libraryId = query.value(1).toInt();
    place.categoryId = query.value(2).toInt();
    place.name = query.value(3).toString();
    place.address = query.value(4).toString();
    place.longitude = query.value(5).toDouble();
    place.latitude = query.value(6).toDouble();
    place.coordinateSystem = query.value(7).toString();
    place.provider = query.value(8).toString();
    place.providerPoiId = query.value(9).toString();
    place.status = query.value(10).toString();
    place.note = query.value(11).toString();
    place.createdAt = QDateTime::fromString(query.value(12).toString(), Qt::ISODate);
    place.updatedAt = QDateTime::fromString(query.value(13).toString(), Qt::ISODate);
    place.deletedAt = QDateTime::fromString(query.value(14).toString(), Qt::ISODate);
    return place;
}

void PlaceRepository::bindPlace(QSqlQuery* query, const Place& place, bool includeId)
{
    query->addBindValue(place.libraryId);
    query->addBindValue(place.categoryId);
    query->addBindValue(place.name.trimmed());
    query->addBindValue(place.address);
    query->addBindValue(place.longitude);
    query->addBindValue(place.latitude);
    query->addBindValue(place.coordinateSystem.isEmpty() ? QStringLiteral("gcj02_amap") : place.coordinateSystem);
    query->addBindValue(place.provider.isEmpty() ? QStringLiteral("amap") : place.provider);
    query->addBindValue(place.providerPoiId);
    query->addBindValue(place.status.isEmpty() ? QStringLiteral("new") : place.status);
    query->addBindValue(place.note);
    query->addBindValue(currentUtc().toString(Qt::ISODate));
    if (includeId) {
        query->addBindValue(place.id);
    }
}

} // namespace DivineMap
