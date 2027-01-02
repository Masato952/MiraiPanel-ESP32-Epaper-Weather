#pragma once

// Relates a JMA report to the current time: which day comes first on the
// screen, and whether a newer report should be out.
// This header has no Arduino dependency, so it also builds on a PC.

#include <initializer_list>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

namespace ReportTime
{

constexpr int64_t Hour = 3600;
constexpr int64_t Day = 24 * Hour;
constexpr int64_t JapanOffset = 9 * Hour;

// Publication and download may take a while.
constexpr int64_t Grace = Hour;

// Any earlier time means that the clock has not been set yet.
inline bool clockIsSet(int64_t now) { return now >= 1767225600; } // 2026-01-01

struct Fields { int year, month, day, hour, minute; };

// Reads "2027-01-02T11:00:00+09:00". JMA always reports Japan time.
inline bool parse(const char* iso, Fields& out)
{
    return iso && sscanf(iso, "%4d-%2d-%2dT%2d:%2d",
        &out.year, &out.month, &out.day, &out.hour, &out.minute) == 5;
}

inline int64_t toUnix(const Fields& t)
{
    // Count years from March, so the leap day comes last.
    const int64_t year = t.month > 2 ? t.year : t.year - 1;
    const int month = (t.month + 9) % 12;
    const int64_t days = 365 * year + year / 4 - year / 100 + year / 400 +
        (153 * month + 2) / 5 + t.day - 1 - 719468;
    return days * Day + t.hour * Hour + t.minute * 60 - JapanOffset;
}

// JMA issues forecasts at 05:00, 11:00 and 17:00 Japan time.
inline int64_t latestIssue(int64_t now)
{
    const int64_t japan = now + JapanOffset;
    const int64_t midnight = japan - japan % Day;
    for (const int hour : {17, 11, 5})
        if (japan >= midnight + hour * Hour)
            return midnight + hour * Hour - JapanOffset;
    return midnight - 7 * Hour - JapanOffset; // 17:00 on the day before
}

// Before the clock is set there is no telling, so nothing counts as outdated.
inline bool outdated(const char* iso, int64_t now)
{
    Fields report;
    return clockIsSet(now) && parse(iso, report) &&
        toUnix(report) < latestIssue(now - Grace);
}

// Writes the first day to show (YYYY-MM-DD) to `out`: today in Japan, or the
// first day of the report if that is later or the clock is not set. Between
// midnight and 05:00 the newest report still starts with yesterday.
inline void firstDay(const char* reportStart, int64_t now, char out[11])
{
    snprintf(out, 11, "%.10s", reportStart ? reportStart : "");
    if (!*out || !clockIsSet(now)) return;

    const time_t japan = now + JapanOffset;
    char today[11];
    strftime(today, sizeof(today), "%Y-%m-%d", gmtime(&japan));
    if (strcmp(today, out) > 0) memcpy(out, today, sizeof(today));
}

} // namespace ReportTime
