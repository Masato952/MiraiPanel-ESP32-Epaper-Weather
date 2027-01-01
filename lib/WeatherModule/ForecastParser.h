#ifndef FORECAST_PARSER_H
#define FORECAST_PARSER_H

// Picks one day out of a JMA forecast document by calendar date.
//
// Array positions cannot identify a day: the weekly series starts on the
// report day in the 05:00 report and on the next day in the 11:00 and 17:00
// reports. This header has no Arduino dependency, so it also builds on a PC.

#include <ArduinoJson.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace ForecastParser
{

constexpr int NO_RAIN_DATA = 255;

struct Day
{
    int weatherCode = -1;
    int rain[4] = {NO_RAIN_DATA, NO_RAIN_DATA, NO_RAIN_DATA, NO_RAIN_DATA};
    float tempMin = NAN;
    float tempMax = NAN;
    const char* wind = "";
    const char* wave = "";
    const char* reliability = "";
};

// Returns the value, or nullptr when JMA left it empty or omitted it.
inline const char* text(JsonVariantConst value)
{
    const char* s = value.as<const char*>();
    return s && *s ? s : nullptr;
}

inline bool sameDate(const char* isoTime, const char* date)
{
    return isoTime && strncmp(isoTime, date, 10) == 0;
}

// Writes the day after `date` (YYYY-MM-DD...) to `out`.
inline bool nextDate(const char* date, char out[11])
{
    int y, m, d;
    if (!date || sscanf(date, "%4d-%2d-%2d", &y, &m, &d) != 3 ||
        y < 1 || m < 1 || m > 12 || d < 1 || d > 31)
        return false;

    static const int lengths[] =
        {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    const int length = lengths[m - 1] + (m == 2 && leap ? 1 : 0);

    if (++d > length)
    {
        d = 1;
        if (++m > 12)
        {
            m = 1;
            ++y;
        }
    }

    return snprintf(out, 11, "%04d-%02d-%02d", y, m, d) == 10;
}

inline int findDate(JsonArrayConst times, const char* date)
{
    int i = 0;
    for (JsonVariantConst time : times)
    {
        if (sameDate(time.as<const char*>(), date))
            return i;
        ++i;
    }
    return -1;
}

inline Day extract(JsonVariantConst root, const char* date)
{
    Day day;
    JsonVariantConst shortTerm = root[0]["timeSeries"];
    JsonVariantConst weekly = root[1]["timeSeries"];

    // Short-term weather, wind and waves
    JsonVariantConst area = shortTerm[0]["areas"][0];
    int i = findDate(shortTerm[0]["timeDefines"], date);
    if (i >= 0)
    {
        if (const char* s = text(area["weatherCodes"][i])) day.weatherCode = atoi(s);
        if (const char* s = text(area["winds"][i])) day.wind = s;
        if (const char* s = text(area["waves"][i])) day.wave = s;
    }

    // Short-term rain probability in six-hour slots
    bool hasRain = false;
    JsonArrayConst times = shortTerm[1]["timeDefines"];
    for (size_t n = 0; n < times.size(); ++n)
    {
        const char* time = times[n];
        const char* value = text(shortTerm[1]["areas"][0]["pops"][n]);
        if (!value || !sameDate(time, date) || strlen(time) < 13)
            continue;
        const int slot = atoi(time + 11) / 6;
        if (slot >= 0 && slot < 4)
        {
            day.rain[slot] = atoi(value);
            hasRain = true;
        }
    }

    // Short-term temperatures: 00:00 is the low, 09:00 is the high
    times = shortTerm[2]["timeDefines"];
    for (size_t n = 0; n < times.size(); ++n)
    {
        const char* time = times[n];
        const char* value = text(shortTerm[2]["areas"][0]["temps"][n]);
        if (!value || !sameDate(time, date) || strlen(time) < 13)
            continue;
        (atoi(time + 11) == 0 ? day.tempMin : day.tempMax) = atof(value);
    }

    // JMA repeats the high in the low's place for the report day.
    if (sameDate(root[0]["reportDatetime"], date) && day.tempMin == day.tempMax)
        day.tempMin = NAN;

    // The weekly forecast fills in what the short-term one does not cover
    area = weekly[0]["areas"][0];
    i = findDate(weekly[0]["timeDefines"], date);
    if (i >= 0)
    {
        if (const char* s = text(area["reliabilities"][i])) day.reliability = s;
        if (day.weatherCode < 0)
            if (const char* s = text(area["weatherCodes"][i])) day.weatherCode = atoi(s);
        if (!hasRain)
            if (const char* s = text(area["pops"][i]))
                for (int& slot : day.rain) slot = atoi(s);
    }

    area = weekly[1]["areas"][0];
    i = findDate(weekly[1]["timeDefines"], date);
    if (i >= 0)
    {
        if (isnan(day.tempMin))
            if (const char* s = text(area["tempsMin"][i])) day.tempMin = atof(s);
        if (isnan(day.tempMax))
            if (const char* s = text(area["tempsMax"][i])) day.tempMax = atof(s);
    }

    return day;
}

} // namespace ForecastParser

#endif
