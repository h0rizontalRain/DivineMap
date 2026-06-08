#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

namespace DivineMap {

class MapBridge : public QObject
{
    Q_OBJECT

public:
    explicit MapBridge(QObject* parent = nullptr);

    Q_INVOKABLE void mapReady();
    Q_INVOKABLE void mapError(const QString& category, const QString& message);
    Q_INVOKABLE void markerClicked(int placeId);
    Q_INVOKABLE void viewportChanged(const QVariantMap& viewport);
    Q_INVOKABLE void pendingMarkerMoved(double longitude, double latitude);
    Q_INVOKABLE void mapCenterResult(double longitude, double latitude);

signals:
    void ready();
    void errorReported(const QString& category, const QString& message);
    void placeMarkerClicked(int placeId);
    void viewportReported(double west, double south, double east, double north, double centerLongitude, double centerLatitude, int zoom);
    void pendingPositionChanged(double longitude, double latitude);
    void mapCenterReceived(double longitude, double latitude);
};

} // namespace DivineMap
