// PC-side checks for lib/WeatherModule/ForecastParser.h. From the project root:
// g++ -std=c++17 -I lib/WeatherModule -I .pio/libdeps/esp32-s3-devkitc1-n8r8/ArduinoJson/src test/forecast_parser_test.cpp -o forecast_test && ./forecast_test
#include "ForecastParser.h"

#include <fstream>
#include <iostream>
#include <string>

static int failures = 0;
#define CHECK(x) do { if (!(x)) { ++failures; std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; } } while (0)

static void checkRain(const ForecastParser::Day& d, int a, int b, int c, int e)
{
    CHECK(d.rain[0] == a); CHECK(d.rain[1] == b);
    CHECK(d.rain[2] == c); CHECK(d.rain[3] == e);
}

int main()
{
    using namespace ForecastParser;
    char next[11];
    CHECK(nextDate("2026-12-31T17:00:00+09:00", next) && !strcmp(next, "2027-01-01"));
    CHECK(nextDate("2028-02-28", next) && !strcmp(next, "2028-02-29"));
    CHECK(nextDate("2027-02-28", next) && !strcmp(next, "2027-03-01"));
    CHECK(!nextDate("", next));
    CHECK(!nextDate(nullptr, next));

    {
        // Real 17:00 report: the weekly series starts tomorrow.
        JsonDocument doc;
        std::ifstream file("test/fixtures/jma_140000_20270101T17.json");
        CHECK(!deserializeJson(doc, file));
        Day d = extract(doc, "2027-01-01");
        CHECK(d.weatherCode == 100);
        CHECK(isnan(d.tempMin)); CHECK(isnan(d.tempMax));
        checkRain(d, 255, 255, 255, 0);
        d = extract(doc, "2027-01-02");
        CHECK(d.weatherCode == 100);
        CHECK(d.tempMin == 2); CHECK(d.tempMax == 10);
        checkRain(d, 0, 0, 0, 0);
        d = extract(doc, "2027-01-03");
        CHECK(d.weatherCode == 101);
        CHECK(d.tempMin == 1); CHECK(d.tempMax == 9);
        checkRain(d, 10, 10, 10, 10);
        // Third column after midnight: only in the weekly forecast
        d = extract(doc, "2027-01-04");
        CHECK(d.weatherCode > 0);
        CHECK(!isnan(d.tempMin)); CHECK(!isnan(d.tempMax));
        CHECK(d.rain[0] != 255);
    }

    {
        // Synthetic 05:00 report across a month end: weekly starts today.
        JsonDocument doc;
        CHECK(!deserializeJson(doc, R"([
          {"reportDatetime":"2027-01-31T05:00:00+09:00","timeSeries":[
            {"timeDefines":["2027-01-31T05:00:00+09:00","2027-02-01T00:00:00+09:00"],
             "areas":[{"weatherCodes":["100","200"]}]},
            {"timeDefines":["2027-01-31T06:00:00+09:00","2027-01-31T12:00:00+09:00","2027-01-31T18:00:00+09:00","2027-02-01T00:00:00+09:00","2027-02-01T06:00:00+09:00"],
             "areas":[{"pops":["10","20","30","40","50"]}]},
            {"timeDefines":["2027-01-31T09:00:00+09:00","2027-01-31T00:00:00+09:00","2027-02-01T00:00:00+09:00","2027-02-01T09:00:00+09:00"],
             "areas":[{"temps":["8","8","-1","7"]}]}]},
          {"timeSeries":[
            {"timeDefines":["2027-01-31T00:00:00+09:00","2027-02-01T00:00:00+09:00","2027-02-02T00:00:00+09:00"],
             "areas":[{"weatherCodes":["100","201","300"],"pops":["","40","80"],"reliabilities":["","","B"]}]},
            {"timeDefines":["2027-01-31T00:00:00+09:00","2027-02-01T00:00:00+09:00","2027-02-02T00:00:00+09:00"],
             "areas":[{"tempsMin":["","0","3"],"tempsMax":["","6","5"]}]}]}])"));
        Day d = extract(doc, "2027-01-31");
        CHECK(d.tempMax == 8); CHECK(isnan(d.tempMin));
        checkRain(d, 255, 10, 20, 30);
        d = extract(doc, "2027-02-01");
        CHECK(d.weatherCode == 200);
        CHECK(d.tempMin == -1); CHECK(d.tempMax == 7);
        checkRain(d, 40, 50, 255, 255);
        d = extract(doc, "2027-02-02");
        CHECK(d.weatherCode == 300); CHECK(!strcmp(d.reliability, "B"));
        CHECK(d.tempMin == 3); CHECK(d.tempMax == 5);
        checkRain(d, 80, 80, 80, 80);
    }

    {
        JsonDocument empty;
        Day d = extract(empty, "2027-01-01");
        CHECK(d.weatherCode == -1); CHECK(isnan(d.tempMax));
    }

    std::cout << (failures ? "FAILED\n" : "All forecast checks passed\n");
    return failures != 0;
}
