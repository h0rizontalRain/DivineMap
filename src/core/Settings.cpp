#include "core/Settings.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QVariant>

namespace DivineMap {

namespace {
QString appConfigDirectory()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (dir.isEmpty()) {
        dir = QDir::homePath() + QStringLiteral("/.divinemap");
    }
    QDir().mkpath(dir);
    return dir;
}

QString appDataDirectory()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty()) {
        dir = QDir::homePath() + QStringLiteral("/DivineMap");
    }
    QDir().mkpath(dir);
    return dir;
}
}

Settings::Settings(const QString& settingsPath)
    : m_settingsPath(settingsPath.isEmpty() ? defaultSettingsPath() : settingsPath)
{
    QDir().mkpath(QFileInfo(m_settingsPath).absolutePath());
}

QString Settings::settingsPath() const
{
    return m_settingsPath;
}

QString Settings::databasePath() const
{
    return valueString(QStringLiteral("Database/Path"), defaultDatabasePath());
}

void Settings::setDatabasePath(const QString& path)
{
    setValue(QStringLiteral("Database/Path"), path);
}

QString Settings::mapProvider() const
{
    return valueString(QStringLiteral("Map/Provider"), QStringLiteral("amap"));
}

QString Settings::defaultCity() const
{
    return valueString(QStringLiteral("Map/DefaultCity"), QString::fromUtf8("北京"));
}

void Settings::setDefaultCity(const QString& value)
{
    setValue(QStringLiteral("Map/DefaultCity"), value.trimmed().isEmpty() ? QString::fromUtf8("北京") : value.trimmed());
}

int Settings::defaultZoom() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.value(QStringLiteral("Map/DefaultZoom"), 12).toInt();
}

void Settings::setDefaultZoom(int value)
{
    setValue(QStringLiteral("Map/DefaultZoom"), qBound(3, value, 18));
}

bool Settings::restoreLastViewport() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.value(QStringLiteral("Map/RestoreLastViewport"), true).toBool();
}

void Settings::setRestoreLastViewport(bool value)
{
    setValue(QStringLiteral("Map/RestoreLastViewport"), value);
}

bool Settings::hasLastViewport() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.contains(QStringLiteral("Map/LastLongitude"))
        && settings.contains(QStringLiteral("Map/LastLatitude"))
        && settings.contains(QStringLiteral("Map/LastZoom"));
}

double Settings::lastLongitude() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.value(QStringLiteral("Map/LastLongitude")).toDouble();
}

double Settings::lastLatitude() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.value(QStringLiteral("Map/LastLatitude")).toDouble();
}

int Settings::lastZoom() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.value(QStringLiteral("Map/LastZoom"), defaultZoom()).toInt();
}

void Settings::setLastViewport(double longitude, double latitude, int zoom)
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    settings.setValue(QStringLiteral("Map/LastLongitude"), longitude);
    settings.setValue(QStringLiteral("Map/LastLatitude"), latitude);
    settings.setValue(QStringLiteral("Map/LastZoom"), zoom);
}

QString Settings::amapJsApiKey() const
{
    return valueString(QStringLiteral("Amap/JsApiKey"), QString());
}

void Settings::setAmapJsApiKey(const QString& value)
{
    setValue(QStringLiteral("Amap/JsApiKey"), value.trimmed());
}

QString Settings::amapJsSecurityCode() const
{
    return valueString(QStringLiteral("Amap/JsSecurityCode"), QString());
}

void Settings::setAmapJsSecurityCode(const QString& value)
{
    setValue(QStringLiteral("Amap/JsSecurityCode"), value.trimmed());
}

QString Settings::amapWebServiceKey() const
{
    return valueString(QStringLiteral("Amap/WebServiceKey"), QString());
}

void Settings::setAmapWebServiceKey(const QString& value)
{
    setValue(QStringLiteral("Amap/WebServiceKey"), value.trimmed());
}

bool Settings::hasMapCredentials() const
{
    return !amapJsApiKey().isEmpty() && !amapJsSecurityCode().isEmpty();
}

bool Settings::hasWebServiceCredentials() const
{
    return !amapWebServiceKey().isEmpty();
}

int Settings::lastLibraryId() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.value(QStringLiteral("Ui/LastLibraryId"), 0).toInt();
}

void Settings::setLastLibraryId(int id)
{
    setValue(QStringLiteral("Ui/LastLibraryId"), id);
}

bool Settings::showOnlyViewportPlaces() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.value(QStringLiteral("Ui/ShowOnlyViewportPlaces"), true).toBool();
}

void Settings::setShowOnlyViewportPlaces(bool value)
{
    setValue(QStringLiteral("Ui/ShowOnlyViewportPlaces"), value);
}

QString Settings::lastSearchKeyword() const
{
    return valueString(QStringLiteral("Search/LastKeyword"), QString());
}

void Settings::setLastSearchKeyword(const QString& value)
{
    setValue(QStringLiteral("Search/LastKeyword"), value);
}

QString Settings::logDirectory() const
{
    return defaultLogDirectory();
}

QString Settings::defaultSettingsPath()
{
    return appConfigDirectory() + QStringLiteral("/DivineMap.ini");
}

QString Settings::defaultDatabasePath()
{
    return appDataDirectory() + QStringLiteral("/DivineMap.sqlite");
}

QString Settings::defaultLogDirectory()
{
    const QString dir = appDataDirectory() + QStringLiteral("/logs");
    QDir().mkpath(dir);
    return dir;
}

QString Settings::valueString(const QString& key, const QString& fallback) const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    return settings.value(key, fallback).toString();
}

void Settings::setValue(const QString& key, const QVariant& value)
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    settings.setValue(key, value);
}

} // namespace DivineMap
