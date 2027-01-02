#ifndef WEATHER_RENDERER_H
#define WEATHER_RENDERER_H

#include "Panel.h"
#include "WeatherData.h"

class WeatherRenderer
{
public:

    void render(
        Panel& panel,
        const WeatherData& data,
        const String& signal,
        const String& webAddress, // empty if there is no web console
        bool outdated
    );

    void renderForecastCard(
        Panel& panel,
        int x,
        int y,
        int w,
        int h,
        const ForecastItem& item
    );

    uint16_t drawIcon(
        Panel& panel,
        int x,
        int y,
        const unsigned char* bmp
    );
    const char* getWeatherText(
        int weatherCode
    );
    const unsigned char* getWeatherIcon(
    int weatherCode,
    const String&
    );
};

#endif