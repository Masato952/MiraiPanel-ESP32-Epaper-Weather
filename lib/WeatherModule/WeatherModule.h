#pragma once

#include "WeatherData.h"

#include <ArduinoJson.h>

// Downloads the JMA forecast for a Japanese municipality.
class WeatherModule
{
public:
    // On failure the previous forecast stays available.
    bool update(const String& city);

    // Moves the days on with the calendar; needs no connection.
    void arrangeDays();

    const WeatherData& data() const { return _data; }

    // True once JMA should have issued a newer forecast than this one.
    bool outdated() const;

private:
    JsonDocument _report;
    WeatherData _data;
};
