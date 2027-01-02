// PC-side checks for lib/WeatherModule/ReportTime.h. From the project root:
// g++ -std=c++17 -I lib/WeatherModule test/report_time_test.cpp -o report_test && ./report_test
#include "ReportTime.h"

#include <iostream>
#include <string>

static int failures = 0;
#define CHECK(x) do { if (!(x)) { ++failures; std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; } } while (0)

static int64_t at(const char* japanTime)
{
    ReportTime::Fields fields;
    CHECK(ReportTime::parse(japanTime, fields));
    return ReportTime::toUnix(fields);
}

static bool outdated(const char* report, const char* now)
{
    return ReportTime::outdated(report, at(now));
}

int main()
{
    CHECK(at("1970-01-01T09:00:00+09:00") == 0);
    CHECK(at("2027-01-02T11:00:00+09:00") == 1798855200);
    CHECK(at("2028-03-01T00:00") - at("2028-02-28T00:00") == 2 * ReportTime::Day);
    CHECK(at("2027-03-01T00:00") - at("2027-02-28T00:00") == ReportTime::Day);

    // Each report stays current until an hour after the next one is due.
    CHECK(!outdated("2027-01-02T05:00", "2027-01-02T11:59"));
    CHECK(outdated("2027-01-02T05:00", "2027-01-02T12:00"));
    CHECK(!outdated("2027-01-02T11:00", "2027-01-02T17:59"));
    CHECK(outdated("2027-01-02T11:00", "2027-01-02T18:00"));

    // The evening report lasts through the night, also over a new year.
    CHECK(!outdated("2026-12-31T17:00", "2027-01-01T00:30"));
    CHECK(!outdated("2026-12-31T17:00", "2027-01-01T05:59"));
    CHECK(outdated("2026-12-31T17:00", "2027-01-01T06:00"));
    CHECK(outdated("2027-01-01T11:00", "2027-01-02T00:30"));

    // Corrected reports come at odd times.
    CHECK(!outdated("2027-01-02T20:14", "2027-01-03T05:30"));
    CHECK(outdated("2027-01-02T20:14", "2027-01-03T06:00"));

    // Unknown clock or report time
    CHECK(!ReportTime::outdated("2027-01-02T11:00", 20));
    CHECK(!ReportTime::outdated("", at("2027-01-02T11:00")));
    CHECK(!ReportTime::outdated(nullptr, at("2027-01-02T11:00")));

    // The first column is today in Japan, whatever day the report starts with.
    const auto first = [](const char* report, int64_t now) {
        char day[11];
        ReportTime::firstDay(report, now, day);
        return std::string(day);
    };
    const char* evening = "2026-12-31T17:00:00+09:00";
    CHECK(first(evening, at("2026-12-31T23:59")) == "2026-12-31");
    CHECK(first(evening, at("2027-01-01T00:00")) == "2027-01-01");
    CHECK(first(evening, at("2027-01-01T08:59")) == "2027-01-01");
    CHECK(first(evening, at("2027-01-03T10:00")) == "2027-01-03");
    CHECK(first(evening, 20) == "2026-12-31");              // clock not set
    CHECK(first("2027-01-02T05:00", at("2027-01-01T23:59")) == "2027-01-02");
    CHECK(first(nullptr, at("2027-01-01T00:00")).empty());

    std::cout << (failures ? "FAILED\n" : "All report time checks passed\n");
    return failures != 0;
}
