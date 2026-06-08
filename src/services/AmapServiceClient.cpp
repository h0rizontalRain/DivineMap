#include "services/AmapServiceClient.h"

#include "core/Logger.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

namespace DivineMap {

AmapServiceClient::AmapServiceClient(QObject* parent)
    : QObject(parent)
{
}

void AmapServiceClient::setWebServiceKey(const QString& key)
{
    m_webServiceKey = key.trimmed();
}

QString AmapServiceClient::webServiceKey() const
{
    return m_webServiceKey;
}

bool AmapServiceClient::hasKey() const
{
    return !m_webServiceKey.isEmpty();
}

void AmapServiceClient::searchKeyword(const QString& keyword, const QString& city)
{
    if (!hasKey()) {
        emit requestFailed(QStringLiteral("missing-key"), QString::fromUtf8("未配置高德 Web Service Key。"), QString());
        return;
    }
    if (keyword.trimmed().isEmpty()) {
        emit searchFinished({});
        return;
    }
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("key"), m_webServiceKey);
    query.addQueryItem(QStringLiteral("keywords"), keyword.trimmed());
    if (!city.trimmed().isEmpty()) {
        query.addQueryItem(QStringLiteral("city"), city.trimmed());
    }
    query.addQueryItem(QStringLiteral("offset"), QStringLiteral("20"));
    query.addQueryItem(QStringLiteral("extensions"), QStringLiteral("base"));
    QNetworkReply* reply = m_network.get(QNetworkRequest(buildUrl(QStringLiteral("/v3/place/text"), query)));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { handleSearchReply(reply); });
}

void AmapServiceClient::reverseGeocode(double longitude, double latitude)
{
    if (!hasKey()) {
        emit requestFailed(QStringLiteral("missing-key"), QString::fromUtf8("未配置高德 Web Service Key。"), QString());
        return;
    }
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("key"), m_webServiceKey);
    query.addQueryItem(QStringLiteral("location"), QStringLiteral("%1,%2").arg(longitude, 0, 'f', 7).arg(latitude, 0, 'f', 7));
    query.addQueryItem(QStringLiteral("extensions"), QStringLiteral("base"));
    QNetworkReply* reply = m_network.get(QNetworkRequest(buildUrl(QStringLiteral("/v3/geocode/regeo"), query)));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { handleReverseGeocodeReply(reply); });
}

void AmapServiceClient::testKey()
{
    if (!hasKey()) {
        emit keyTestFinished(false, QString::fromUtf8("Web Service Key 为空。"));
        return;
    }
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("key"), m_webServiceKey);
    query.addQueryItem(QStringLiteral("keywords"), QString::fromUtf8("北京"));
    query.addQueryItem(QStringLiteral("city"), QString::fromUtf8("北京"));
    query.addQueryItem(QStringLiteral("offset"), QStringLiteral("1"));
    QNetworkReply* reply = m_network.get(QNetworkRequest(buildUrl(QStringLiteral("/v3/place/text"), query)));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { handleKeyTestReply(reply); });
}

QUrl AmapServiceClient::buildUrl(const QString& path, const QUrlQuery& query) const
{
    QUrl url(QStringLiteral("https://restapi.amap.com") + path);
    url.setQuery(query);
    return url;
}

void AmapServiceClient::handleSearchReply(QNetworkReply* reply)
{
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        emit requestFailed(QStringLiteral("network"), QString::fromUtf8("网络请求失败。"), reply->errorString());
        return;
    }
    const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
    const QJsonObject root = document.object();
    QString category;
    QString message;
    if (parseCommonFailure(root, &category, &message)) {
        emit requestFailed(category, message, QString::fromUtf8("AMap response: %1").arg(QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact))));
        return;
    }
    QList<SearchCandidate> candidates;
    const QJsonArray pois = root.value(QStringLiteral("pois")).toArray();
    for (const QJsonValue& value : pois) {
        const SearchCandidate candidate = candidateFromJson(value.toObject());
        if (!candidate.name.isEmpty()) {
            candidates.append(candidate);
        }
    }
    emit searchFinished(candidates);
}

void AmapServiceClient::handleReverseGeocodeReply(QNetworkReply* reply)
{
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        emit requestFailed(QStringLiteral("network"), QString::fromUtf8("网络请求失败。"), reply->errorString());
        return;
    }
    const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
    const QJsonObject root = document.object();
    QString category;
    QString message;
    if (parseCommonFailure(root, &category, &message)) {
        emit requestFailed(category, message, QString::fromUtf8("AMap response: %1").arg(QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact))));
        return;
    }
    const QJsonObject regeocode = root.value(QStringLiteral("regeocode")).toObject();
    emit reverseGeocodeFinished(regeocode.value(QStringLiteral("formatted_address")).toString());
}

void AmapServiceClient::handleKeyTestReply(QNetworkReply* reply)
{
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        emit keyTestFinished(false, QString::fromUtf8("网络请求失败：%1").arg(reply->errorString()));
        return;
    }
    const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
    QString category;
    QString message;
    if (parseCommonFailure(root, &category, &message)) {
        emit keyTestFinished(false, message);
        return;
    }
    emit keyTestFinished(true, QString::fromUtf8("Web Service Key 可用。"));
}

bool AmapServiceClient::parseCommonFailure(const QJsonObject& root, QString* category, QString* message) const
{
    if (root.value(QStringLiteral("status")).toString() == QStringLiteral("1")) {
        return false;
    }
    const QString info = root.value(QStringLiteral("info")).toString();
    const QString infoCode = root.value(QStringLiteral("infocode")).toString();
    if (category) {
        *category = infoCode.startsWith(QLatin1String("100")) ? QStringLiteral("credential") : QStringLiteral("amap");
    }
    if (message) {
        *message = info.isEmpty()
            ? QString::fromUtf8("高德服务返回错误。")
            : QString::fromUtf8("高德服务错误：%1").arg(info);
    }
    return true;
}

SearchCandidate AmapServiceClient::candidateFromJson(const QJsonObject& object)
{
    SearchCandidate candidate;
    candidate.name = object.value(QStringLiteral("name")).toString();
    candidate.address = object.value(QStringLiteral("address")).toVariant().toString();
    candidate.providerPoiId = object.value(QStringLiteral("id")).toString();
    const QString location = object.value(QStringLiteral("location")).toString();
    const QStringList parts = location.split(QLatin1Char(','));
    if (parts.size() == 2) {
        candidate.longitude = parts.at(0).toDouble();
        candidate.latitude = parts.at(1).toDouble();
    }
    return candidate;
}

} // namespace DivineMap
