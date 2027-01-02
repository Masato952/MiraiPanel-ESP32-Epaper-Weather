#ifndef WEATHER_MODULE_H
#define WEATHER_MODULE_H

#include <Arduino.h>
#include <ArduinoJson.h>

#include "WeatherData.h"

// Forward declarations
class DisplayManager;
class ConfigManager;
class StateManager;

// ============================================
// WeatherModule
// ============================================

class WeatherModule
{
public:

    // ====================================
    // Fetch Result
    // ====================================

    enum class FetchResult
    {
        SUCCESS,
        WIFI_ERROR,
        HTTP_ERROR,
        PARSE_ERROR,
        CITY_ERROR,
        TIMEOUT
    };

    // ====================================
    // Constructor
    // ====================================

    WeatherModule();

    // ====================================
    // Begin
    // ====================================

    void begin(
        ConfigManager* config
    );

    // ====================================
    // Fetch
    // ====================================

    FetchResult fetchWeatherData();

    // ====================================
    // Data Access
    // ====================================

    const WeatherData& getData() const
    {
        return _data;
    }

private:

    // ====================================
    // Managers
    // ====================================

    ConfigManager* _config;

    // ====================================
    // Weather Data
    // ====================================

    WeatherData _data;

    String buildForecastUrlFromCityName(
        const String& cityName
    );
};

#endif
