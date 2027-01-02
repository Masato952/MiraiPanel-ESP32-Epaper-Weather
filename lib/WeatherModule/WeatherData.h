#ifndef WEATHER_DATA_H
#define WEATHER_DATA_H

#include <Arduino.h>
#include <math.h>

// ============================================
// 1 Day Forecast
// ============================================

struct ForecastItem
{
    // ====================================
    // Date
    // ====================================

    // 2026-05-13T00:00:00+09:00
    String dateTime;

    // 今日 / 明日 / 明後日
    String dayLabel;

    // ====================================
    // Weather
    // ====================================

    // JMA weather code
    // 100 / 101 / 200 / 300 ...
    // -1: no data
    int weatherCode = -1;

    // Wind text
    // 東の風　後　南の風
    String windText;

    // Wave text
    // 1メートル
    String waveText;

    // ====================================
    // Rain Probability
    // ====================================

    // [%]
    // 20 / 30 / 70 ...
    // 255: no data
    int rainProbability[4] = {255, 255, 255, 255};

    // ====================================
    // Temperature
    // ====================================

    // min temp
    float tempMin = NAN;

    // max temp
    float tempMax = NAN;

    // ====================================
    // Reliability
    // ====================================

    // A / B / C
    String reliability;
};

// ============================================
// Weather Data
// ============================================

struct WeatherData
{
    // ====================================
    // Publishing Info
    // ====================================

    // 横浜地方気象台
    String publishingOffice;

    String wifiText;
    String cityName;
    // 2026-05-13T11:00:00+09:00
    String reportDatetime;

    // ====================================
    // Forecast
    // ====================================

    ForecastItem today;

    ForecastItem tomorrow;

    ForecastItem dayAfterTomorrow;
};

#endif
