#include "map/MapBridge.h"

namespace DivineMap {

MapBridge::MapBridge(QObject* parent)
    : QObject(parent)
{
}

void MapBridge::mapReady()
{
    emit ready();
}

void MapBridge::mapError(const QString& category, const QString& message)
{
    emit errorReported(category, message);
}

void MapBridge::markerClicked(int placeId)
{
    emit placeMarkerClicked(placeId);
}

void MapBridge::viewportChanged(const QVariantMap& viewport)
{
    emit viewportReported(
        viewport.value(QStringLiteral("west")).toDouble(),
        viewport.value(QStringLiteral("south")).toDouble(),
        viewport.value(QStringLiteral("east")).toDouble(),
        viewport.value(QStringLiteral("north")).toDouble(),
        viewport.value(QStringLiteral("centerLongitude")).toDouble(),
        viewport.value(QStringLiteral("centerLatitude")).toDouble(),
        viewport.value(QStringLiteral("zoom")).toInt());
}

void MapBridge::pendingMarkerMoved(double longitude, double latitude)
{
    emit pendingPositionChanged(longitude, latitude);
}

void MapBridge::mapCenterResult(double longitude, double latitude)
{
    emit mapCenterReceived(longitude, latitude);
}

} // namespace DivineMap
