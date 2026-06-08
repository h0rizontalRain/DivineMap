#pragma once

#include "models/PlaceModels.h"

#include <QJsonObject>
#include <QString>

namespace DivineMap {

class ExportService
{
public:
    static QString csvForPlaces(const QList<Place>& places,
                                const QList<PlaceLibrary>& libraries,
                                const QList<Category>& categories);
    static QJsonObject backupJson(const QList<Place>& places,
                                  const QList<PlaceLibrary>& libraries,
                                  const QList<Category>& categories,
                                  int schemaVersion);
    static bool writeTextFile(const QString& path, const QString& contents, QString* errorMessage);
    static bool writeJsonFile(const QString& path, const QJsonObject& object, QString* errorMessage);
};

} // namespace DivineMap
