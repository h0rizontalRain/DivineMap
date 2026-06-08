#include "core/Database.h"
#include "repositories/PlaceRepository.h"

#include <QTemporaryDir>
#include <QtTest>

using namespace DivineMap;

class TestRepository : public QObject
{
    Q_OBJECT

private slots:
    void crudSoftDeleteAndCategoryMigration()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Database database;
        QVERIFY(database.open(dir.path() + QStringLiteral("/repo.sqlite")));
        PlaceRepository repository(&database);

        PlaceLibrary library = repository.defaultLibrary();
        Category uncategorized = repository.uncategorizedCategory();
        Category custom;
        custom.name = QString::fromUtf8("自定义");
        custom.color = QStringLiteral("#123456");
        custom.sortOrder = 99;
        QVERIFY2(repository.createCategory(&custom), qPrintable(repository.lastError()));

        Place place;
        place.libraryId = library.id;
        place.categoryId = custom.id;
        place.name = QString::fromUtf8("测试地点");
        place.longitude = 116.397428;
        place.latitude = 39.90923;
        place.status = QStringLiteral("new");
        QVERIFY2(repository.createPlace(&place), qPrintable(repository.lastError()));
        QVERIFY(place.id > 0);

        QVERIFY2(repository.deleteCategory(custom.id), qPrintable(repository.lastError()));
        Place moved;
        QVERIFY(repository.findPlace(place.id, &moved));
        QCOMPARE(moved.categoryId, uncategorized.id);

        QVERIFY2(repository.softDeletePlace(place.id), qPrintable(repository.lastError()));
        QVERIFY(!repository.findPlace(place.id, &moved));
        QVERIFY(repository.allActivePlaces().isEmpty());
    }

    void rejectsDuplicateLibraryNamesAndNonEmptyLibraryDelete()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Database database;
        QVERIFY(database.open(dir.path() + QStringLiteral("/repo.sqlite")));
        PlaceRepository repository(&database);

        PlaceLibrary duplicate;
        duplicate.name = defaultLibraryName();
        duplicate.color = QStringLiteral("#000000");
        QVERIFY(!repository.createLibrary(&duplicate));

        Place place;
        place.libraryId = repository.defaultLibrary().id;
        place.categoryId = repository.uncategorizedCategory().id;
        place.name = QString::fromUtf8("地点");
        place.longitude = 116.0;
        place.latitude = 39.0;
        QVERIFY(repository.createPlace(&place));
        QVERIFY(!repository.deleteLibrary(place.libraryId));
    }
};

QTEST_MAIN(TestRepository)
#include "test_repository.moc"
