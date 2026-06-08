#include "core/Settings.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace DivineMap;

class TestSettings : public QObject
{
    Q_OBJECT

private slots:
    void defaultsAndCredentialAvailability()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Settings settings(dir.path() + QStringLiteral("/settings.ini"));

        QCOMPARE(settings.mapProvider(), QStringLiteral("amap"));
        QCOMPARE(settings.defaultCity(), QString::fromUtf8("北京"));
        QCOMPARE(settings.defaultZoom(), 12);
        QVERIFY(settings.restoreLastViewport());
        QVERIFY(!settings.hasMapCredentials());
        QVERIFY(!settings.hasWebServiceCredentials());
        QVERIFY(settings.databasePath().endsWith(QStringLiteral("DivineMap.sqlite")));

        settings.setAmapJsApiKey(QStringLiteral("js-key"));
        settings.setAmapJsSecurityCode(QStringLiteral("security"));
        settings.setAmapWebServiceKey(QStringLiteral("service-key"));
        settings.setDefaultCity(QString::fromUtf8("上海"));
        settings.setDefaultZoom(20);
        settings.setRestoreLastViewport(false);

        QVERIFY(settings.hasMapCredentials());
        QVERIFY(settings.hasWebServiceCredentials());
        QCOMPARE(settings.defaultCity(), QString::fromUtf8("上海"));
        QCOMPARE(settings.defaultZoom(), 18);
        QVERIFY(!settings.restoreLastViewport());
    }
};

QTEST_MAIN(TestSettings)
#include "test_settings.moc"
