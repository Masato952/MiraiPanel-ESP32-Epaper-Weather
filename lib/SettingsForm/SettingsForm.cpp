#include "SettingsForm.h"

#include "CityMap.h"

static SettingsForm::Result refuse(const String& message, int status = 400)
{
    return {status, message};
}

SettingsForm::Result SettingsForm::apply(
    const Reader& read, Settings& settings, bool allowWebPassword)
{
    Settings next = settings;
    String value;

    const auto number = [&](const char* field, int& target, int low, int high) {
        if (read(field, value)) target = constrain((int)value.toInt(), low, high);
    };
    number("refresh_interval", next.refreshMinutes, 1, 24 * 60);
    number("full_refresh_every_n", next.fullRefreshEvery, 1, 100);
    number("timezone_offset", next.utcOffsetHours, -12, 14);

    if (read("wifi_ssid", value))
    {
        if (value.isEmpty() || value.length() > 32)
            return refuse("The network name must be 1 to 32 bytes long.");
        if (value != next.wifiName) next.wifiPassword = "";
        next.wifiName = value;
    }
    if (read("wifi_password", value) && !value.isEmpty())
    {
        // 64 characters are a raw key instead of a passphrase.
        if (value.length() < 8 || value.length() > 64)
            return refuse("The Wi-Fi password must be 8 to 64 characters long.");
        next.wifiPassword = value;
    }

    if (allowWebPassword && read("web_password", value) && !value.isEmpty())
    {
        if (value.length() < Settings::MinPasswordLength || value.length() > 64)
            return refuse("The web password must be 12 to 64 characters long.");
        next.webPassword = value;
    }

    if (read("weather_city", value))
    {
        value.trim();
        String office;
        const auto found = CityMap::findOffice(value, office);
        if (found == CityMap::Result::NOT_FOUND)
            return refuse("City not found: " + value +
                "\nUse the full Japanese name, for example 川崎市.");
        if (found != CityMap::Result::FOUND)
            return refuse("City list could not be read", 500);
        next.city = value;
    }

    if (!next.save()) return refuse("Settings could not be stored", 500);
    settings = next;
    return {200, "OK"};
}
