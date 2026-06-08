#include "core/Database.h"
#include "models/PlaceModels.h"
#include "repositories/PlaceRepository.h"

#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

using namespace DivineMap;

class TestDatabase : public QObject
{
    Q_OBJECT

private slots:
    void initializesSchemaAndDefaults()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Database database;
        QVERIFY2(database.open(dir.path() + QStringLiteral("/places.sqlite")), qPrintable(database.lastError()));
        QCOMPARE(database.schemaVersion(), 1);
        QCOMPARE(database.status(), Database::OpenStatus::Ready);

        PlaceRepository repository(&database);
        QCOMPARE(repository.activeLibraries().size(), 1);
        QCOMPARE(repository.activeLibraries().first().name, defaultLibraryName());
        QCOMPARE(repository.activeCategories().size(), defaultCategoryNames().size());
        QCOMPARE(repository.uncategorizedCategory().name, uncategorizedCategoryName());
    }

    void newerVersionPreventsWrites()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.path() + QStringLiteral("/newer.sqlite");
        {
            Database database;
            QVERIFY(database.open(path));
            QSqlQuery query(database.connection());
            QVERIFY(query.exec(QStringLiteral("UPDATE app_metadata SET value='99' WHERE key='schema_version'")));
        }
        Database reopened;
        QVERIFY(reopened.open(path));
        QCOMPARE(reopened.status(), Database::OpenStatus::ReadOnlyNewerVersion);
        QVERIFY(!reopened.isWritable());
    }
};

QTEST_MAIN(TestDatabase)
#include "test_database.moc"
