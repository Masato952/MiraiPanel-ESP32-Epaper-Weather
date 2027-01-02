#include "WeatherModule.h"

#include "AppLog.h"
#include "CityMap.h"
#include "ForecastParser.h"
#include "ReportTime.h"

#include <HTTPClient.h>
#include <time.h>

// "2027-01-02" becomes "1月2日(土)"
static String dayLabel(const char* date)
{
    static const char* const weekdays[] = {"日", "月", "火", "水", "木", "金", "土"};

    struct tm day = {};
    sscanf(date, "%d-%d-%d", &day.tm_year, &day.tm_mon, &day.tm_mday);
    day.tm_year -= 1900;
    day.tm_mon -= 1;
    day.tm_hour = 12;
    mktime(&day); // fills in the weekday

    char label[32];
    snprintf(label, sizeof(label), "%d月%d日(%s)",
        day.tm_mon + 1, day.tm_mday, weekdays[day.tm_wday]);
    return label;
}

static ForecastItem forecastFor(JsonVariantConst report, const char* date)
{
    const ForecastParser::Day day = ForecastParser::extract(report, date);

    ForecastItem item;
    item.dateTime = date;
    item.dayLabel = dayLabel(date);
    item.weatherCode = day.weatherCode;
    item.windText = day.wind;
    item.waveText = day.wave;
    item.tempMin = day.tempMin;
    item.tempMax = day.tempMax;
    item.reliability = day.reliability;
    memcpy(item.rainProbability, day.rain, sizeof(day.rain));

    AppLog::line("[Weather] %s code=%d rain=%d/%d/%d/%d min=%.0f max=%.0f",
        date, day.weatherCode, day.rain[0], day.rain[1], day.rain[2], day.rain[3],
        day.tempMin, day.tempMax);
    return item;
}

static bool download(const String& office, JsonDocument& report)
{
    HTTPClient request;
    request.setTimeout(15000);
    request.begin("https://www.jma.go.jp/bosai/forecast/data/forecast/" + office + ".json");

    const int status = request.GET();
    if (status != HTTP_CODE_OK)
    {
        AppLog::line("[Weather] Download failed: %d", status);
        request.end();
        return false;
    }

    const auto problem = deserializeJson(report, request.getString());
    request.end();
    if (problem) AppLog::line("[Weather] Unreadable forecast: %s", problem.c_str());
    return !problem;
}

bool WeatherModule::outdated() const
{
    return ReportTime::outdated(_data.reportDatetime.c_str(), time(nullptr));
}

bool WeatherModule::update(const String& city)
{
    const bool fetched = fetch(city);
    if (!_report.isNull()) arrangeDays();
    return fetched;
}

bool WeatherModule::fetch(const String& city)
{
    String office;
    if (CityMap::findOffice(city, office) != CityMap::Result::FOUND)
    {
        AppLog::line("[Weather] No forecast office for %s", city.c_str());
        return false;
    }

    JsonDocument report;
    if (!download(office, report)) return false;

    char next[11];
    if (!ForecastParser::nextDate(report[0]["timeSeries"][0]["timeDefines"][0], next))
    {
        AppLog::line("[Weather] Forecast has no valid date");
        return false;
    }

    // The name changes together with its forecast.
    _data.cityName = city;
    _data.publishingOffice = report[0]["publishingOffice"] | "";
    _data.reportDatetime = report[0]["reportDatetime"] | "";
    _report = std::move(report);
    AppLog::line("[Weather] %s, report %s", city.c_str(), _data.reportDatetime.c_str());
    return true;
}

void WeatherModule::arrangeDays()
{
    char today[11];
    char tomorrow[11];
    char dayAfter[11];
    ReportTime::firstDay(
        _report[0]["timeSeries"][0]["timeDefines"][0], time(nullptr), today);
    ForecastParser::nextDate(today, tomorrow);
    ForecastParser::nextDate(tomorrow, dayAfter);

    _data.today = forecastFor(_report, today);
    _data.tomorrow = forecastFor(_report, tomorrow);
    _data.dayAfterTomorrow = forecastFor(_report, dayAfter);
}
