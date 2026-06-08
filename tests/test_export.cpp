#include "services/ExportService.h"

#include <QJsonArray>
#include <QtTest>

using namespace DivineMap;

class TestExport : public QObject
{
    Q_OBJECT

private slots:
    void csvAndJsonContainExpectedFields()
    {
        PlaceLibrary library;
        library.id = 1;
        library.name = QString::fromUtf8("默认地点库");
        Category category;
        category.id = 2;
        category.name = QString::fromUtf8("未分类");
        Place place;
        place.id = 3;
        place.libraryId = library.id;
        place.categoryId = category.id;
        place.name = QStringLiteral("Cafe, A");
        place.address = QStringLiteral("Road");
        place.longitude = 116.1;
        place.latitude = 39.2;
        place.status = QStringLiteral("new");
        place.providerPoiId = QStringLiteral("poi");

        const QString csv = ExportService::csvForPlaces({place}, {library}, {category});
        QVERIFY(csv.contains(QStringLiteral("\"Cafe, A\"")));
        QVERIFY(csv.contains(QStringLiteral("provider_poi_id")));

        const QJsonObject backup = ExportService::backupJson({place}, {library}, {category}, 1);
        QCOMPARE(backup.value(QStringLiteral("schemaVersion")).toInt(), 1);
        QCOMPARE(backup.value(QStringLiteral("places")).toArray().size(), 1);
        QCOMPARE(backup.value(QStringLiteral("libraries")).toArray().size(), 1);
        QCOMPARE(backup.value(QStringLiteral("categories")).toArray().size(), 1);
    }
};

QTEST_MAIN(TestExport)
#include "test_export.moc"
