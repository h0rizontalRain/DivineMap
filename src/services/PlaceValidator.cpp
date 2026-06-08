#include "services/PlaceValidator.h"

namespace DivineMap {

ValidationResult PlaceValidator::validate(const Place& place)
{
    ValidationResult result;
    if (place.name.trimmed().isEmpty()) {
        result.addError(QString::fromUtf8("地点名称不能为空。"));
    }
    if (place.libraryId <= 0) {
        result.addError(QString::fromUtf8("请选择地点库。"));
    }
    if (place.categoryId <= 0) {
        result.addError(QString::fromUtf8("请选择分类。"));
    }
    if (!isValidLongitude(place.longitude)) {
        result.addError(QString::fromUtf8("经度必须在 -180 到 180 之间。"));
    }
    if (!isValidLatitude(place.latitude)) {
        result.addError(QString::fromUtf8("纬度必须在 -90 到 90 之间。"));
    }
    if (place.coordinateSystem.trimmed().isEmpty()) {
        result.addError(QString::fromUtf8("坐标系不能为空。"));
    }
    if (place.provider.trimmed().isEmpty()) {
        result.addError(QString::fromUtf8("数据来源不能为空。"));
    }
    if (!statusValues().contains(place.status)) {
        result.addError(QString::fromUtf8("地点状态无效。"));
    }
    return result;
}

bool PlaceValidator::isValidLongitude(double value)
{
    return value >= -180.0 && value <= 180.0;
}

bool PlaceValidator::isValidLatitude(double value)
{
    return value >= -90.0 && value <= 90.0;
}

} // namespace DivineMap
