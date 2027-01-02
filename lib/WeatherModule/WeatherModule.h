#pragma once

#include "WeatherData.h"

// Downloads the JMA forecast for a Japanese municipality.
class WeatherModule
{
public:
    // On failure the previous forecast stays available.
    bool update(const String& city);

    const WeatherData& data() const { return _data; }

private:
    WeatherData _data;
};
