#include "WeatherModule.h"

#include "ConfigManager.h"
#include "ForecastParser.h"

#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

// ============================================
// Constructor
// ============================================
String WeatherModule::buildForecastUrlFromCityName(
    const String& cityName
)
{
    DEBUG_PRINTF(
        "[WeatherModule] city=%s\n",
        cityName.c_str()
    );
    File file =
        LittleFS.open(
            "/citymap.json",
            "r"
        );

    if (!file)
    {
        DEBUG_PRINTLN(
            "[WeatherModule][ERROR] citymap.json open failed\n"
        );

        return "";
    }

    JsonDocument doc;

    DeserializationError error =
        deserializeJson(
            doc,
            file
        );

    file.close();

    if (error)
    {
        DEBUG_PRINTLN(
            "[WeatherModule][ERROR] citymap.json parse failed\n"
        );

        return "";
    }

    // ====================================
    // Check city exists
    // ====================================

    if (
        !doc[cityName]
            .is<JsonObject>()
    )
    {
        DEBUG_PRINTF(
            "[WeatherModule][ERROR] city not found: %s\n",
            cityName.c_str()
        );

        return "";
    }

    // ====================================
    // Get office code
    // ====================================

    String officeCode =
        doc[cityName]
           ["officeCode"]
        .as<String>();

    DEBUG_PRINTF(
        "[WeatherModule] city=%s office=%s\n",
        cityName.c_str(),
        officeCode.c_str()
    );

    // ====================================
    // Build URL
    // ====================================

    String url =
        "https://www.jma.go.jp/bosai/forecast/data/forecast/" +
        officeCode +
        ".json";

    DEBUG_PRINTF(
        "[WeatherModule] forecastUrl=%s\n",
        url.c_str()
    );

    return url;
}

WeatherModule::WeatherModule()
    : _config(nullptr)
{
}

// ============================================
// Begin
// ============================================

void WeatherModule::begin(ConfigManager* config)
{
    _config = config;
}

String formatDateLabel(
    const String& isoTime
)
{
    int year =
        isoTime.substring(0, 4).toInt();

    int month =
        isoTime.substring(5, 7).toInt();

    int day =
        isoTime.substring(8, 10).toInt();

    struct tm t = {};

    t.tm_year = year - 1900;
    t.tm_mon  = month - 1;
    t.tm_mday = day;

    mktime(&t);

    const char* weekStr[] =
    {
        "日",
        "月",
        "火",
        "水",
        "木",
        "金",
        "土"
    };

    char buf[32];

    snprintf(
        buf,
        sizeof(buf),
        "%d月%d日(%s)",
        month,
        day,
        weekStr[t.tm_wday]
    );

    return String(buf);
}

// ============================================
// Forecast Helper
// ============================================

static void fillForecastItem(
    ForecastItem& item,
    JsonVariantConst root,
    const char* date
)
{
    const ForecastParser::Day day =
        ForecastParser::extract(root, date);

    item.dateTime = date;
    item.dayLabel = formatDateLabel(date);
    item.weatherCode = day.weatherCode;
    item.windText = day.wind;
    item.waveText = day.wave;
    item.tempMin = day.tempMin;
    item.tempMax = day.tempMax;
    item.reliability = day.reliability;

    for (int i = 0; i < 4; i++)
    {
        item.rainProbability[i] = day.rain[i];
    }
}

// ============================================
// Fetch Weather
// ============================================

WeatherModule::FetchResult
WeatherModule::fetchWeatherData()
{
    if (WiFi.status() != WL_CONNECTED)
        return FetchResult::WIFI_ERROR;

    _data.cityName = _config->getWeatherCity();
    String url =
        buildForecastUrlFromCityName(
            _data.cityName
        );

    HTTPClient http;

    http.setTimeout(HTTP_TIMEOUT_MS);

    http.begin(url);

    int httpCode =
        http.GET();

    if (httpCode != HTTP_CODE_OK)
    {
        http.end();

        return FetchResult::HTTP_ERROR;
    }

    String payload =
        http.getString();

    http.end();

    JsonDocument doc;

    DeserializationError error =
        deserializeJson(doc, payload);

    if (error)
    {
        DEBUG_PRINTF(
            "[WeatherModule][ERROR] JSON parse failed: %s\n",
            error.c_str()
        );

        return FetchResult::PARSE_ERROR;
    }

    // ============================================
    // Dates
    // ============================================

    const char* firstTime =
        doc[0]["timeSeries"][0]["timeDefines"][0];

    const String today =
        String(firstTime ? firstTime : "").substring(0, 10);

    char tomorrow[11];
    char dayAfterTomorrow[11];

    if (
        !ForecastParser::nextDate(today.c_str(), tomorrow) ||
        !ForecastParser::nextDate(tomorrow, dayAfterTomorrow)
    )
    {
        DEBUG_PRINTLN(
            "[WeatherModule][ERROR] forecast has no valid date\n"
        );

        return FetchResult::PARSE_ERROR;
    }

    // ============================================
    // Common Info
    // ============================================

    _data.publishingOffice =
        doc[0]["publishingOffice"] | "";

    _data.reportDatetime =
        doc[0]["reportDatetime"] | "";

    // ============================================
    // Three Days
    // ============================================

    fillForecastItem(_data.today, doc, today.c_str());
    fillForecastItem(_data.tomorrow, doc, tomorrow);
    fillForecastItem(_data.dayAfterTomorrow, doc, dayAfterTomorrow);

    // ============================================
    // Debug Output
    // ============================================

    DEBUG_PRINTF(
        "[WeatherModule] Today: code=%d rain=%d/%d/%d/%d min=%.0f max=%.0f wind=%s\n",
        _data.today.weatherCode,

        _data.today.rainProbability[0],
        _data.today.rainProbability[1],
        _data.today.rainProbability[2],
        _data.today.rainProbability[3],

        _data.today.tempMin,
        _data.today.tempMax,
        _data.today.windText.c_str()
    );

    DEBUG_PRINTF(
        "[WeatherModule] Tomorrow: code=%d rain=%d/%d/%d/%d min=%.0f max=%.0f reliability=%s\n",
        _data.tomorrow.weatherCode,

        _data.tomorrow.rainProbability[0],
        _data.tomorrow.rainProbability[1],
        _data.tomorrow.rainProbability[2],
        _data.tomorrow.rainProbability[3],

        _data.tomorrow.tempMin,
        _data.tomorrow.tempMax,
        _data.tomorrow.reliability.c_str()
    );

    DEBUG_PRINTF(
        "[WeatherModule] DayAfterTomorrow: code=%d rain=%d/%d/%d/%d min=%.0f max=%.0f reliability=%s\n",
        _data.dayAfterTomorrow.weatherCode,

        _data.dayAfterTomorrow.rainProbability[0],
        _data.dayAfterTomorrow.rainProbability[1],
        _data.dayAfterTomorrow.rainProbability[2],
        _data.dayAfterTomorrow.rainProbability[3],

        _data.dayAfterTomorrow.tempMin,
        _data.dayAfterTomorrow.tempMax,
        _data.dayAfterTomorrow.reliability.c_str()
    );
    return FetchResult::SUCCESS;
}

// ============================================
// Forecast
// ============================================

// WeatherModule::FetchResult
// WeatherModule::fetchForecast()
// {
//     return FetchResult::SUCCESS;
// }
