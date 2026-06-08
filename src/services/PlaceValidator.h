#pragma once

#include "models/PlaceModels.h"

namespace DivineMap {

class PlaceValidator
{
public:
    static ValidationResult validate(const Place& place);
    static bool isValidLongitude(double value);
    static bool isValidLatitude(double value);
};

} // namespace DivineMap
