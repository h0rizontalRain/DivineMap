#pragma once

#include "models/PlaceModels.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>
#include <QUrlQuery>

namespace DivineMap {

class AmapServiceClient : public QObject
{
    Q_OBJECT

public:
    explicit AmapServiceClient(QObject* parent = nullptr);

    void setWebServiceKey(const QString& key);
    QString webServiceKey() const;
    bool hasKey() const;

    void searchKeyword(const QString& keyword, const QString& city);
    void reverseGeocode(double longitude, double latitude);
    void testKey();

signals:
    void searchFinished(const QList<DivineMap::SearchCandidate>& candidates);
    void reverseGeocodeFinished(const QString& address);
    void keyTestFinished(bool ok, const QString& message);
    void requestFailed(const QString& category, const QString& message, const QString& details);

private:
    QUrl buildUrl(const QString& path, const QUrlQuery& query) const;
    void handleSearchReply(QNetworkReply* reply);
    void handleReverseGeocodeReply(QNetworkReply* reply);
    void handleKeyTestReply(QNetworkReply* reply);
    bool parseCommonFailure(const QJsonObject& root, QString* category, QString* message) const;
    static SearchCandidate candidateFromJson(const QJsonObject& object);

    QString m_webServiceKey;
    QNetworkAccessManager m_network;
};

} // namespace DivineMap
