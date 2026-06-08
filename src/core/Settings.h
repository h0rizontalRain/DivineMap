#pragma once

#include <QCoreApplication>
#include <QSettings>
#include <QString>

namespace DivineMap {

class Settings
{
public:
    explicit Settings(const QString& settingsPath = QString());

    QString settingsPath() const;
    QString databasePath() const;
    void setDatabasePath(const QString& path);

    QString mapProvider() const;
    QString defaultCity() const;
    void setDefaultCity(const QString& value);
    int defaultZoom() const;
    void setDefaultZoom(int value);
    bool restoreLastViewport() const;
    void setRestoreLastViewport(bool value);
    bool hasLastViewport() const;
    double lastLongitude() const;
    double lastLatitude() const;
    int lastZoom() const;
    void setLastViewport(double longitude, double latitude, int zoom);

    QString amapJsApiKey() const;
    void setAmapJsApiKey(const QString& value);
    QString amapJsSecurityCode() const;
    void setAmapJsSecurityCode(const QString& value);
    QString amapWebServiceKey() const;
    void setAmapWebServiceKey(const QString& value);

    bool hasMapCredentials() const;
    bool hasWebServiceCredentials() const;

    int lastLibraryId() const;
    void setLastLibraryId(int id);
    bool showOnlyViewportPlaces() const;
    void setShowOnlyViewportPlaces(bool value);
    QString lastSearchKeyword() const;
    void setLastSearchKeyword(const QString& value);

    QString logDirectory() const;
    static QString defaultSettingsPath();
    static QString defaultDatabasePath();
    static QString defaultLogDirectory();

private:
    QString valueString(const QString& key, const QString& fallback) const;
    void setValue(const QString& key, const QVariant& value);

    QString m_settingsPath;
};

} // namespace DivineMap
