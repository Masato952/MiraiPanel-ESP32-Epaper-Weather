#pragma once

#include <Arduino.h>

// User settings, stored as /config.json on LittleFS.
struct Settings
{
    String wifiName;
    String wifiPassword;

    // The web console and OTA stay off unless these are long enough.
    String webPassword;
    String otaPassword;

    String city = "川崎市";
    int refreshMinutes = 10;
    int fullRefreshEvery = 6;
    int utcOffsetHours = 9;

    static constexpr size_t MinPasswordLength = 12;
    bool webEnabled() const { return webPassword.length() >= MinPasswordLength; }
    bool otaEnabled() const { return otaPassword.length() >= MinPasswordLength; }

    // Missing entries keep their current value.
    bool load();

    // The old file survives unless the new one was written completely.
    bool save() const;
};
