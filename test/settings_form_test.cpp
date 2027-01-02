// PC-side checks for lib/SettingsForm. From the project root:
// g++ -std=c++17 -I test/stubs -I lib/Settings -I lib/SettingsForm test/settings_form_test.cpp lib/SettingsForm/SettingsForm.cpp -o form_test && ./form_test
#include "CityMap.h"
#include "SettingsForm.h"

#include <iostream>
#include <map>

static int failures = 0;
#define CHECK(x) do { if (!(x)) { ++failures; std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; } } while (0)

static bool saveWorks = true;
static int saves = 0;
bool Settings::save() const { ++saves; return saveWorks; }

CityMap::Result CityMap::findOffice(const String& city, String& office)
{
    if (city == "unreadable") return Result::MAP_ERROR;
    if (city != "川崎市" && city != "神戸市") return Result::NOT_FOUND;
    office = "140000";
    return Result::FOUND;
}

using Fields = std::map<std::string, std::string>;

static int apply(const Fields& fields, Settings& settings, bool setup = true)
{
    return SettingsForm::apply([&](const char* name, String& value) {
        const auto found = fields.find(name);
        if (found == fields.end()) return false;
        value = found->second;
        return true;
    }, settings, setup).status;
}

static Settings saved()
{
    Settings settings;
    settings.wifiName = "home";
    settings.wifiPassword = "old-password";
    settings.webPassword = "web-password-1";
    settings.otaPassword = "ota-password-1";
    return settings;
}

int main()
{
    { // Blank passwords keep the saved ones.
        Settings s = saved();
        CHECK(apply({{"wifi_ssid", "home"}, {"wifi_password", ""},
            {"web_password", ""}, {"weather_city", " 神戸市 "}}, s) == 200);
        CHECK(s.wifiPassword == "old-password");
        CHECK(s.webPassword == "web-password-1");
        CHECK(s.otaPassword == "ota-password-1");
        CHECK(s.city == "神戸市");
    }
    { // A different network never inherits the old password.
        Settings s = saved();
        CHECK(apply({{"wifi_ssid", "cafe"}, {"wifi_password", ""}}, s) == 200);
        CHECK(s.wifiName == "cafe" && s.wifiPassword.isEmpty());
        CHECK(apply({{"wifi_ssid", "new"}, {"wifi_password", " a+b&c=d "}}, s) == 200);
        CHECK(s.wifiPassword == " a+b&c=d ");
    }
    { // One bad field rejects everything, without writing to flash.
        const Fields bad[] = {
            {{"wifi_ssid", ""}},
            {{"wifi_ssid", std::string(33, 'x')}},
            {{"wifi_ssid", "new"}, {"wifi_password", "1234567"}},
            {{"wifi_ssid", "new"}, {"wifi_password", std::string(65, 'x')}},
            {{"wifi_ssid", "new"}, {"web_password", "too-short"}},
            {{"wifi_ssid", "new"}, {"weather_city", "川崎"}},
        };
        saves = 0;
        for (const auto& fields : bad)
        {
            Settings s = saved();
            CHECK(apply(fields, s) == 400);
            CHECK(s.wifiName == "home" && s.wifiPassword == "old-password");
        }
        Settings s = saved();
        CHECK(apply({{"weather_city", "unreadable"}}, s) == 500);
        CHECK(saves == 0);
    }
    { // A failed write leaves the running settings alone.
        Settings s = saved();
        saveWorks = false;
        CHECK(apply({{"wifi_ssid", "new"}}, s) == 500);
        CHECK(s.wifiName == "home");
        saveWorks = true;
    }
    { // Limits are inclusive, and numbers are clamped.
        Settings s = saved();
        CHECK(apply({{"wifi_ssid", std::string(32, 'x')},
            {"wifi_password", "12345678"}, {"web_password", "123456789012"},
            {"refresh_interval", "0"}, {"full_refresh_every_n", "999"},
            {"timezone_offset", "0"}}, s) == 200);
        CHECK(s.webPassword == "123456789012");
        CHECK(s.refreshMinutes == 1 && s.fullRefreshEvery == 100 && s.utcOffsetHours == 0);
    }
    { // The web console cannot change its own password.
        Settings s = saved();
        CHECK(apply({{"web_password", "another-password"}}, s, false) == 200);
        CHECK(s.webPassword == "web-password-1");
    }

    std::cout << (failures ? "FAILED\n" : "All settings form checks passed\n");
    return failures != 0;
}
