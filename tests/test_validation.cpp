#include "core/Database.h"
#include "repositories/PlaceRepository.h"
#include "services/PlaceValidator.h"

#include <QTemporaryDir>
#include <QtTest>

using namespace DivineMap;

class TestValidation : public QObject
{
    Q_OBJECT

private slots:
    void validatesRequiredFields()
    {
        Place invalid;
        invalid.longitude = 200.0;
        invalid.latitude = 95.0;
        const ValidationResult result = PlaceValidator::validate(invalid);
        QVERIFY(!result.valid);
        QVERIFY(result.messages.size() >= 4);
    }

    void detectsProviderAndNearbyDuplicates()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Database database;
        QVERIFY(database.open(dir.path() + QStringLiteral("/duplicates.sqlite")));
        PlaceRepository repository(&database);

        Place base;
        base.libraryId = repository.defaultLibrary().id;
        base.categoryId = repository.uncategorizedCategory().id;
        base.name = QStringLiteral("A");
        base.longitude = 116.397428;
        base.latitude = 39.90923;
        base.providerPoiId = QStringLiteral("poi-1");
        QVERIFY(repository.createPlace(&base));

        Place samePoi = base;
        samePoi.id = 0;
        samePoi.name = QStringLiteral("B");
        QCOMPARE(repository.findDuplicate(samePoi).type, DuplicateType::ProviderPoiId);

        Place nearby = base;
        nearby.id = 0;
        nearby.providerPoiId.clear();
        nearby.longitude = 116.3975;
        nearby.latitude = 39.9092;
        QCOMPARE(repository.findDuplicate(nearby).type, DuplicateType::NearbyCoordinates);
    }
};

QTEST_MAIN(TestValidation)
#include "test_validation.moc"
