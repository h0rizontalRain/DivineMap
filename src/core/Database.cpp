#include "core/Database.h"

#include "models/PlaceModels.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QUuid>
#include <QVariant>

namespace DivineMap {

Database::Database()
    : m_connectionName(QStringLiteral("DivineMap_%1").arg(QUuid::createUuid().toString(QUuid::Id128)))
{
}

Database::~Database()
{
    close();
}

bool Database::open(const QString& databasePath)
{
    close();
    m_databasePath = databasePath;
    QDir().mkpath(QFileInfo(databasePath).absolutePath());

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_db.setDatabaseName(databasePath);
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        m_status = OpenStatus::Failed;
        return false;
    }
    return applyMigrations();
}

void Database::close()
{
    if (m_db.isValid()) {
        if (m_db.isOpen()) {
            m_db.close();
        }
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connectionName);
    }
    m_status = OpenStatus::Closed;
}

QSqlDatabase Database::connection() const
{
    return QSqlDatabase::database(m_connectionName);
}

QString Database::connectionName() const
{
    return m_connectionName;
}

QString Database::databasePath() const
{
    return m_databasePath;
}

QString Database::lastError() const
{
    return m_lastError;
}

Database::OpenStatus Database::status() const
{
    return m_status;
}

bool Database::isWritable() const
{
    return m_status == OpenStatus::Ready;
}

int Database::schemaVersion() const
{
    bool ok = false;
    const int version = readSchemaVersion(&ok);
    return ok ? version : 0;
}

bool Database::applyMigrations()
{
    bool ok = false;
    int version = readSchemaVersion(&ok);
    if (!ok || version == 0) {
        if (!initializeVersion1()) {
            m_status = OpenStatus::Failed;
            return false;
        }
        version = 1;
    }
    if (version > supportedSchemaVersion) {
        m_status = OpenStatus::ReadOnlyNewerVersion;
        m_lastError = QStringLiteral("Database schema version %1 is newer than supported version %2.")
            .arg(version)
            .arg(supportedSchemaVersion);
        return true;
    }
    m_status = OpenStatus::Ready;
    return true;
}

bool Database::initializeVersion1()
{
    QSqlDatabase db = connection();
    if (!db.transaction()) {
        m_lastError = db.lastError().text();
        return false;
    }

    const QStringList statements = {
        QStringLiteral("CREATE TABLE IF NOT EXISTS app_metadata (key TEXT PRIMARY KEY, value TEXT NOT NULL)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS place_libraries ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                       "name TEXT NOT NULL,"
                       "color TEXT NOT NULL,"
                       "visible INTEGER NOT NULL,"
                       "sort_order INTEGER NOT NULL,"
                       "created_at TEXT NOT NULL,"
                       "updated_at TEXT NOT NULL,"
                       "deleted_at TEXT)"),
        QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS idx_place_libraries_active_name "
                       "ON place_libraries(name) WHERE deleted_at IS NULL"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS categories ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                       "name TEXT NOT NULL,"
                       "color TEXT,"
                       "sort_order INTEGER NOT NULL,"
                       "is_builtin INTEGER NOT NULL,"
                       "created_at TEXT NOT NULL,"
                       "updated_at TEXT NOT NULL,"
                       "deleted_at TEXT)"),
        QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS idx_categories_active_name "
                       "ON categories(name) WHERE deleted_at IS NULL"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS places ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                       "library_id INTEGER NOT NULL,"
                       "category_id INTEGER NOT NULL,"
                       "name TEXT NOT NULL,"
                       "address TEXT,"
                       "longitude REAL NOT NULL,"
                       "latitude REAL NOT NULL,"
                       "coordinate_system TEXT NOT NULL,"
                       "provider TEXT NOT NULL,"
                       "provider_poi_id TEXT,"
                       "status TEXT NOT NULL,"
                       "note TEXT,"
                       "created_at TEXT NOT NULL,"
                       "updated_at TEXT NOT NULL,"
                       "deleted_at TEXT,"
                       "FOREIGN KEY(library_id) REFERENCES place_libraries(id),"
                       "FOREIGN KEY(category_id) REFERENCES categories(id))"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_places_active_library ON places(library_id) WHERE deleted_at IS NULL"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_places_active_category ON places(category_id) WHERE deleted_at IS NULL"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_places_provider_poi ON places(provider, provider_poi_id) WHERE deleted_at IS NULL")
    };

    for (const QString& statement : statements) {
        if (!execSql(statement)) {
            db.rollback();
            return false;
        }
    }

    const QString now = currentUtc().toString(Qt::ISODate);
    QSqlQuery query(db);
    query.prepare(QStringLiteral("INSERT INTO place_libraries(name, color, visible, sort_order, created_at, updated_at) "
                                 "VALUES(?, ?, 1, 0, ?, ?)"));
    query.addBindValue(defaultLibraryName());
    query.addBindValue(QStringLiteral("#1f77b4"));
    query.addBindValue(now);
    query.addBindValue(now);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        db.rollback();
        return false;
    }

    int order = 0;
    for (const QString& categoryName : defaultCategoryNames()) {
        QSqlQuery categoryQuery(db);
        categoryQuery.prepare(QStringLiteral("INSERT INTO categories(name, color, sort_order, is_builtin, created_at, updated_at) "
                                             "VALUES(?, ?, ?, ?, ?, ?)"));
        categoryQuery.addBindValue(categoryName);
        categoryQuery.addBindValue(categoryName == uncategorizedCategoryName() ? QStringLiteral("#888888") : QStringLiteral("#4c9f70"));
        categoryQuery.addBindValue(order++);
        categoryQuery.addBindValue(categoryName == uncategorizedCategoryName() ? 1 : 0);
        categoryQuery.addBindValue(now);
        categoryQuery.addBindValue(now);
        if (!categoryQuery.exec()) {
            m_lastError = categoryQuery.lastError().text();
            db.rollback();
            return false;
        }
    }

    if (!setSchemaVersion(1)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = db.lastError().text();
        return false;
    }
    return true;
}

bool Database::execSql(const QString& sql)
{
    QSqlQuery query(connection());
    if (!query.exec(sql)) {
        m_lastError = query.lastError().text() + QStringLiteral(" SQL: ") + sql;
        return false;
    }
    return true;
}

bool Database::tableExists(const QString& tableName) const
{
    return connection().tables().contains(tableName);
}

int Database::readSchemaVersion(bool* ok) const
{
    if (ok) {
        *ok = false;
    }
    if (!m_db.isOpen() || !tableExists(QStringLiteral("app_metadata"))) {
        if (ok) {
            *ok = true;
        }
        return 0;
    }
    QSqlQuery query(connection());
    query.prepare(QStringLiteral("SELECT value FROM app_metadata WHERE key = 'schema_version'"));
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return 0;
    }
    if (!query.next()) {
        if (ok) {
            *ok = true;
        }
        return 0;
    }
    bool converted = false;
    const int version = query.value(0).toString().toInt(&converted);
    if (ok) {
        *ok = converted;
    }
    return converted ? version : 0;
}

bool Database::setSchemaVersion(int version)
{
    QSqlQuery query(connection());
    query.prepare(QStringLiteral("INSERT OR REPLACE INTO app_metadata(key, value) VALUES('schema_version', ?)"));
    query.addBindValue(QString::number(version));
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return true;
}

} // namespace DivineMap
