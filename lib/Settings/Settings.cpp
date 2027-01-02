#include "Settings.h"

#include "AppLog.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

static const char* const SettingsPath = "/config.json";
static const char* const PendingPath = "/config.json.tmp";

bool Settings::load()
{
    File file = LittleFS.open(SettingsPath);
    if (!file)
    {
        AppLog::line("[Settings] No config.json; using defaults");
        return false;
    }

    JsonDocument json;
    const auto problem = deserializeJson(json, file);
    file.close();
    if (problem)
    {
        AppLog::line("[Settings] config.json is not valid: %s", problem.c_str());
        return false;
    }

    wifiName = json["wifi"]["ssid"] | wifiName;
    wifiPassword = json["wifi"]["password"] | wifiPassword;
    webPassword = json["security"]["web_password"] | webPassword;
    otaPassword = json["security"]["ota_password"] | otaPassword;
    city = json["weather"]["city"] | city;
    refreshMinutes = json["display"]["refresh_interval_minutes"] | refreshMinutes;
    fullRefreshEvery = json["display"]["full_refresh_every_n"] | fullRefreshEvery;
    utcOffsetHours = json["display"]["timezone_offset_hours"] | utcOffsetHours;

    AppLog::line("[Settings] Loaded");
    return true;
}

bool Settings::save() const
{
    JsonDocument json;
    json["wifi"]["ssid"] = wifiName;
    json["wifi"]["password"] = wifiPassword;
    json["security"]["web_password"] = webPassword;
    json["security"]["ota_password"] = otaPassword;
    json["weather"]["city"] = city;
    json["display"]["refresh_interval_minutes"] = refreshMinutes;
    json["display"]["full_refresh_every_n"] = fullRefreshEvery;
    json["display"]["timezone_offset_hours"] = utcOffsetHours;
    if (json.overflowed()) return false;

    const size_t expected = measureJsonPretty(json);
    File pending = LittleFS.open(PendingPath, "w");
    if (pending)
    {
        serializeJsonPretty(json, pending);
        pending.close();
    }

    // Check what reached the flash, not what the write call reported.
    File check = LittleFS.open(PendingPath);
    const bool complete = check && check.size() == expected;
    check.close();

    if (complete && LittleFS.rename(PendingPath, SettingsPath))
    {
        AppLog::line("[Settings] Saved");
        return true;
    }

    LittleFS.remove(PendingPath);
    AppLog::line("[Settings] Could not be saved");
    return false;
}
