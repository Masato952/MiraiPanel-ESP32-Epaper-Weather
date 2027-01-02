#ifndef CITY_MAP_H
#define CITY_MAP_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

// Looks up the JMA office code for a municipality in /citymap.json.
namespace CityMap
{

enum class Result
{
    FOUND,
    NOT_FOUND,
    MAP_ERROR
};

inline Result findOffice(const String& city, String& officeCode)
{
    File file = LittleFS.open("/citymap.json", "r");
    if (!file)
        return Result::MAP_ERROR;

    // Keep only the requested city in memory.
    JsonDocument filter;
    filter[city]["officeCode"] = true;

    JsonDocument doc;
    const DeserializationError error = deserializeJson(
        doc, file, DeserializationOption::Filter(filter));
    file.close();

    if (error)
        return Result::MAP_ERROR;

    const char* code = doc[city]["officeCode"];
    if (!code || !*code)
        return Result::NOT_FOUND;

    officeCode = code;
    return Result::FOUND;
}

} // namespace CityMap

#endif
