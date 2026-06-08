#include "models/PlaceModels.h"

#include <QtMath>

namespace DivineMap {

QString defaultLibraryName()
{
    return QString::fromUtf8("默认地点库");
}

QString uncategorizedCategoryName()
{
    return QString::fromUtf8("未分类");
}

QStringList defaultCategoryNames()
{
    return {
        QString::fromUtf8("未分类"),
        QString::fromUtf8("餐饮"),
        QString::fromUtf8("景点"),
        QString::fromUtf8("工作"),
        QString::fromUtf8("住宿"),
        QString::fromUtf8("交通"),
        QString::fromUtf8("其他")
    };
}

QStringList statusValues()
{
    return {
        QStringLiteral("new"),
        QStringLiteral("planned"),
        QStringLiteral("visited"),
        QStringLiteral("confirmed"),
        QStringLiteral("discarded")
    };
}

QString statusLabel(const QString& status)
{
    static const QMap<QString, QString> labels = {
        {QStringLiteral("new"), QString::fromUtf8("新建")},
        {QStringLiteral("planned"), QString::fromUtf8("计划去")},
        {QStringLiteral("visited"), QString::fromUtf8("已到访")},
        {QStringLiteral("confirmed"), QString::fromUtf8("已确认")},
        {QStringLiteral("discarded"), QString::fromUtf8("已放弃")}
    };
    return labels.value(status, status);
}

QDateTime currentUtc()
{
    return QDateTime::currentDateTimeUtc();
}

double distanceMeters(double longitudeA, double latitudeA, double longitudeB, double latitudeB)
{
    constexpr double earthRadiusMeters = 6371000.0;
    const double lat1 = qDegreesToRadians(latitudeA);
    const double lat2 = qDegreesToRadians(latitudeB);
    const double deltaLat = qDegreesToRadians(latitudeB - latitudeA);
    const double deltaLon = qDegreesToRadians(longitudeB - longitudeA);
    const double a = qSin(deltaLat / 2.0) * qSin(deltaLat / 2.0)
        + qCos(lat1) * qCos(lat2) * qSin(deltaLon / 2.0) * qSin(deltaLon / 2.0);
    const double c = 2.0 * qAtan2(qSqrt(a), qSqrt(1.0 - a));
    return earthRadiusMeters * c;
}

QString csvEscape(const QString& value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    if (escaped.contains(QLatin1Char(','))
        || escaped.contains(QLatin1Char('"'))
        || escaped.contains(QLatin1Char('\n'))
        || escaped.contains(QLatin1Char('\r'))) {
        escaped.prepend(QLatin1Char('"'));
        escaped.append(QLatin1Char('"'));
    }
    return escaped;
}

} // namespace DivineMap
