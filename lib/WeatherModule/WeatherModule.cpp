#include "WeatherModule.h"

#include "ConfigManager.h"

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
// Rain Helper
// ============================================

void clearRainProbability(
    int rain[4]
)
{
    for (int i = 0; i < 4; i++)
    {
        rain[i] = 255;
    }
}

void fillDailyRainProbability(
    int rain[4],
    int value
)
{
    for (int i = 0; i < 4; i++)
    {
        rain[i] = value;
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
    // Index Defines
    // ============================================

    static constexpr int IDX_TODAY = 0;
    static constexpr int IDX_TOMORROW = 1;
    static constexpr int IDX_DAY_AFTER_TOMORROW = 2;

    // ============================================
    // Root
    // ============================================

    JsonObject rootToday =
        doc[IDX_TODAY];

    JsonObject rootWeekly =
        doc[IDX_TOMORROW];

    // ============================================
    // Common Info
    // ============================================

    _data.publishingOffice =
        (const char*)
        rootToday["publishingOffice"];

    _data.reportDatetime =
        (const char*)
        rootToday["reportDatetime"];

    // ============================================
    // Today JSON
    // ============================================

    JsonObject todayWeatherArea =
        rootToday["timeSeries"][0]["areas"][0];

    JsonArray todayTimeDefines =
        rootToday["timeSeries"][0]["timeDefines"];

    JsonObject todayPopArea =
        rootToday["timeSeries"][1]["areas"][0];

    JsonArray popTimeDefines =
        rootToday["timeSeries"][1]["timeDefines"];

    JsonObject todayTempArea =
        rootToday["timeSeries"][2]["areas"][0];

    // ============================================
    // Weekly JSON
    // ============================================

    JsonObject weeklyWeatherArea =
        rootWeekly["timeSeries"][0]["areas"][0];

    JsonArray weeklyTimeDefines =
        rootWeekly["timeSeries"][0]["timeDefines"];

    JsonObject weeklyTempArea =
        rootWeekly["timeSeries"][1]["areas"][0];

    // ============================================
    // TODAY
    // ============================================

    _data.today.dayLabel =
        formatDateLabel(
            todayTimeDefines[IDX_TODAY]
        );

    _data.today.dateTime =
        (const char*)
        todayTimeDefines[IDX_TODAY];

    _data.today.weatherCode =
        String(
            (const char*)
            todayWeatherArea["weatherCodes"][IDX_TODAY]
        ).toInt();

    _data.today.windText =
        (const char*)
        todayWeatherArea["winds"][IDX_TODAY];

    _data.today.waveText =
        (const char*)
        todayWeatherArea["waves"][IDX_TODAY];

    // ============================================
    // TODAY / TOMORROW RAIN
    // ============================================

    clearRainProbability(
        _data.today.rainProbability
    );

    clearRainProbability(
        _data.tomorrow.rainProbability
    );

    JsonArray pops =
        todayPopArea["pops"];

    String reportTime =
        rootToday["reportDatetime"];

    int currentDay =
        reportTime.substring(8, 10).toInt();

    for (int i = 0; i < pops.size(); i++)
    {
        String timeStr =
            (const char*)
            popTimeDefines[i];

        String popStr =
            (const char*)
            pops[i];

        int day =
            timeStr.substring(8, 10).toInt();

        int hour =
            timeStr.substring(11, 13).toInt();

        int slot =
            hour / 6;

        if (slot < 0 || slot > 3)
            continue;

        int value = 255;

        if (popStr.length() > 0)
        {
            value =
                popStr.toInt();
        }

        // today

        if (day == currentDay)
        {
            _data.today
                .rainProbability[slot] =
                    value;
        }

        // tomorrow

        else if (day == currentDay + 1)
        {
            _data.tomorrow
                .rainProbability[slot] =
                    value;
        }
    }

    // ============================================
    // TODAY TEMP
    // ============================================

    _data.today.tempMin = 0;

    _data.today.tempMax = 0;

    JsonArray todayTemps =
        todayTempArea["temps"];

    DEBUG_PRINTF(
        "[WeatherModule] todayTemps size=%d\n",
        todayTemps.size()
    );

    for (int i = 0; i < todayTemps.size(); i++)
    {
        DEBUG_PRINTF(
            "[WeatherModule] todayTemps[%d]=%s\n",
            i,
            (const char*)todayTemps[i]
        );
    }

    // --------------------------------------------
    // Daytime JSON
    //
    // ["27","27","17","25"]
    // today max / today max / tomorrow min / tomorrow max
    // --------------------------------------------

    if (todayTemps.size() >= 4)
    {
        _data.today.tempMin =
            String(
                (const char*)
                todayTemps[2]
            ).toFloat();

        _data.today.tempMax =
            String(
                (const char*)
                todayTemps[3]
            ).toFloat();
    }

    // --------------------------------------------
    // Evening JSON
    //
    // ["17","26"]
    // tomorrow min / tomorrow max
    // --------------------------------------------

    else if (todayTemps.size() >= 2)
    {
        _data.today.tempMin =
            String(
                (const char*)
                todayTemps[0]
            ).toFloat();

        _data.today.tempMax =
            String(
                (const char*)
                todayTemps[1]
            ).toFloat();
    }

    // ============================================
    // TOMORROW
    // ============================================

    _data.tomorrow.dayLabel =
        formatDateLabel(
            weeklyTimeDefines[IDX_TOMORROW]
        );

    _data.tomorrow.dateTime =
        (const char*)
        weeklyTimeDefines[IDX_TOMORROW];

    _data.tomorrow.weatherCode =
        String(
            (const char*)
            weeklyWeatherArea["weatherCodes"][IDX_TOMORROW]
        ).toInt();

    _data.tomorrow.windText =
        "";

    _data.tomorrow.waveText =
        "";

    String tomorrowMin =
        (const char*)
        weeklyTempArea["tempsMin"][IDX_TOMORROW];

    if (tomorrowMin.length() == 0)
        tomorrowMin = "0";

    _data.tomorrow.tempMin =
        tomorrowMin.toFloat();

    String tomorrowMax =
        (const char*)
        weeklyTempArea["tempsMax"][IDX_TOMORROW];

    if (tomorrowMax.length() == 0)
        tomorrowMax = "0";

    _data.tomorrow.tempMax =
        tomorrowMax.toFloat();

    _data.tomorrow.reliability =
        (const char*)
        weeklyWeatherArea["reliabilities"][IDX_TOMORROW];

    // ============================================
    // DAY AFTER TOMORROW
    // ============================================

    _data.dayAfterTomorrow.dayLabel =
        formatDateLabel(
            weeklyTimeDefines[IDX_DAY_AFTER_TOMORROW]
        );

    _data.dayAfterTomorrow.dateTime =
        (const char*)
        weeklyTimeDefines[IDX_DAY_AFTER_TOMORROW];

    _data.dayAfterTomorrow.weatherCode =
        String(
            (const char*)
            weeklyWeatherArea["weatherCodes"][IDX_DAY_AFTER_TOMORROW]
        ).toInt();

    _data.dayAfterTomorrow.windText =
        "";

    _data.dayAfterTomorrow.waveText =
        "";

    // ============================================
    // DAY AFTER TOMORROW RAIN
    // ============================================

    clearRainProbability(
        _data.dayAfterTomorrow
            .rainProbability
    );

    String afterPop =
        (const char*)
        weeklyWeatherArea["pops"][IDX_DAY_AFTER_TOMORROW];

    int afterValue = 255;

    if (afterPop.length() > 0)
    {
        afterValue =
            afterPop.toInt();
    }

    fillDailyRainProbability(
        _data.dayAfterTomorrow
            .rainProbability,
        afterValue
    );

    String afterMin =
        (const char*)
        weeklyTempArea["tempsMin"][IDX_DAY_AFTER_TOMORROW];

    if (afterMin.length() == 0)
        afterMin = "0";

    _data.dayAfterTomorrow.tempMin =
        afterMin.toFloat();

    String afterMax =
        (const char*)
        weeklyTempArea["tempsMax"][IDX_DAY_AFTER_TOMORROW];

    if (afterMax.length() == 0)
        afterMax = "0";

    _data.dayAfterTomorrow.tempMax =
        afterMax.toFloat();

    _data.dayAfterTomorrow.reliability =
        (const char*)
        weeklyWeatherArea["reliabilities"][IDX_DAY_AFTER_TOMORROW];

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
