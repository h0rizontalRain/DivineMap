#pragma once

#include "core/Database.h"
#include "models/PlaceModels.h"

#include <QList>
#include <QString>

namespace DivineMap {

class PlaceRepository
{
public:
    explicit PlaceRepository(Database* database);

    QString lastError() const;

    QList<PlaceLibrary> activeLibraries() const;
    PlaceLibrary defaultLibrary() const;
    bool createLibrary(PlaceLibrary* library);
    bool updateLibrary(const PlaceLibrary& library);
    bool deleteLibrary(int libraryId);

    QList<Category> activeCategories() const;
    Category uncategorizedCategory() const;
    bool createCategory(Category* category);
    bool updateCategory(const Category& category);
    bool deleteCategory(int categoryId);

    QList<Place> activePlaces(const PlaceFilter& filter = PlaceFilter()) const;
    QList<Place> allActivePlaces() const;
    bool findPlace(int id, Place* place) const;
    bool createPlace(Place* place);
    bool updatePlace(const Place& place);
    bool softDeletePlace(int id);

    DuplicateResult findDuplicate(const Place& place) const;

private:
    QSqlDatabase db() const;
    bool ensureWritable() const;
    bool nameExists(const QString& tableName, const QString& name, int excludingId = 0) const;
    int activePlaceCountForLibrary(int libraryId) const;
    int uncategorizedCategoryId() const;
    QString nowIso() const;
    static PlaceLibrary readLibrary(const QSqlQuery& query);
    static Category readCategory(const QSqlQuery& query);
    static Place readPlace(const QSqlQuery& query);
    static void bindPlace(QSqlQuery* query, const Place& place, bool includeId);

    Database* m_database = nullptr;
    mutable QString m_lastError;
};

} // namespace DivineMap
