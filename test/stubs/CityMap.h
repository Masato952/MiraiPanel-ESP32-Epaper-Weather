#pragma once
#include <Arduino.h>

namespace CityMap
{
enum class Result { FOUND, NOT_FOUND, MAP_ERROR };
Result findOffice(const String& city, String& officeCode); // in the test
}
