#pragma once

#include "WeatherData.h"

#include <ArduinoJson.h>

// Downloads the JMA forecast for a Japanese municipality.
class WeatherModule
{
public:
    // On failure the previous forecast stays available. Either way the days
    // move on with the calendar.
    bool update(const String& city);

    const WeatherData& data() const { return _data; }

    // True once JMA should have issued a newer forecast than this one.
    bool outdated() const;

private:
    bool fetch(const String& city);
    void arrangeDays();

    JsonDocument _report;
    WeatherData _data;
};
