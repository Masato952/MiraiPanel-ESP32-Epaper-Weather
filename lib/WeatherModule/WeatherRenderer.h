#ifndef WEATHER_RENDERER_H
#define WEATHER_RENDERER_H

#include "DisplayManager.h"
#include "WeatherData.h"

class WeatherRenderer
{
public:

    void render(
        DisplayManager& displayManager,
        const WeatherData& data
    );

    void renderForecastCard(
        DisplayManager& displayManager,
        int x,
        int y,
        int w,
        int h,
        const ForecastItem& item
    );

    uint16_t drawIcon(
        DisplayManager& displayManager,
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