#pragma once

#include <QSqlDatabase>
#include <QString>

namespace DivineMap {

class Database
{
public:
    enum class OpenStatus
    {
        Closed,
        Ready,
        ReadOnlyNewerVersion,
        Failed
    };

    Database();
    ~Database();

    bool open(const QString& databasePath);
    void close();

    QSqlDatabase connection() const;
    QString connectionName() const;
    QString databasePath() const;
    QString lastError() const;
    OpenStatus status() const;
    bool isWritable() const;
    int schemaVersion() const;

    static constexpr int supportedSchemaVersion = 1;

private:
    bool applyMigrations();
    bool initializeVersion1();
    bool execSql(const QString& sql);
    bool tableExists(const QString& tableName) const;
    int readSchemaVersion(bool* ok) const;
    bool setSchemaVersion(int version);

    QString m_connectionName;
    QString m_databasePath;
    mutable QString m_lastError;
    OpenStatus m_status = OpenStatus::Closed;
    QSqlDatabase m_db;
};

} // namespace DivineMap
