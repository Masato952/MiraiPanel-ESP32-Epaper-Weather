#include "ConfigManager.h"

// =============================================================================
// Constructor
// =============================================================================

ConfigManager::ConfigManager()
    : _loaded(false)
{
    loadDefaults();
}

// =============================================================================
// Load Configuration from FileSystem
// =============================================================================

bool ConfigManager::load()
{
    DEBUG_PRINTLN(
        "[ConfigManager] Loading configuration..."
    );

    // =========================================
    // Check exists
    // =========================================

    if (
        !FileSystemManager::exists(
            CONFIG_FILE_PATH
        )
    )
    {
        DEBUG_PRINTLN(
            "[ConfigManager] Config file not found, using defaults"
        );

        loadDefaults();

        return false;
    }

    // =========================================
    // Open file
    // =========================================

    File configFile =
        FileSystemManager::open(
            CONFIG_FILE_PATH,
            "r"
        );

    if (!configFile)
    {
        DEBUG_PRINTLN(
            "[ConfigManager] Failed to open config file"
        );

        return false;
    }

    // =========================================
    // Parse JSON
    // =========================================

    JsonDocument doc;

    DeserializationError error =
        deserializeJson(
            doc,
            configFile
        );

    configFile.close();

    if (error)
    {
        DEBUG_PRINTF(
            "[ConfigManager] JSON parse error: %s\n",
            error.c_str()
        );

        return false;
    }

    // =========================================
    // WiFi
    // =========================================

    JsonObject wifi =
        doc["wifi"];

    if (wifi)
    {
        _wifiSSID =
            wifi["ssid"] |
            DEFAULT_WIFI_SSID;

        _wifiPassword =
            wifi["password"] |
            DEFAULT_WIFI_PASSWORD;
    }

    // =========================================
    // Security and weather
    // =========================================

    JsonObject security = doc["security"];
    _webPassword = security["web_password"] | "";
    _otaPassword = security["ota_password"] | "";

    JsonObject weather =
        doc["weather"];

    if (weather)
    {
        _weatherCity =
            weather["city"] |
            DEFAULT_WEATHER_CITY;
    }

    // =========================================
    // Display
    // =========================================

    JsonObject display =
        doc["display"];

    if (display)
    {
        _refreshIntervalMinutes =
            display["refresh_interval_minutes"] |
            REFRESH_INTERVAL_MINUTES;

        _fullRefreshEveryN =
            display["full_refresh_every_n"] |
            FULL_REFRESH_EVERY_N;

        _timezoneOffsetHours =
            display["timezone_offset_hours"] |
            DEFAULT_TIMEZONE_OFFSET;
    }

    _loaded = true;

    DEBUG_PRINTLN(
        "[ConfigManager] Configuration loaded successfully"
    );

    return true;
}

// =============================================================================
// Load Default Values
// =============================================================================

void ConfigManager::loadDefaults()
{
    DEBUG_PRINTLN(
        "[ConfigManager] Loading default values"
    );

    // =========================================
    // WiFi
    // =========================================

    _wifiSSID =
        DEFAULT_WIFI_SSID;

    _wifiPassword =
        DEFAULT_WIFI_PASSWORD;
    _webPassword = "";
    _otaPassword = "";

    // =========================================
    // Weather
    // =========================================

    _weatherCity =
        DEFAULT_WEATHER_CITY;

    // =========================================
    // Display
    // =========================================

    _refreshIntervalMinutes =
        REFRESH_INTERVAL_MINUTES;

    _fullRefreshEveryN =
        FULL_REFRESH_EVERY_N;

    _timezoneOffsetHours =
        DEFAULT_TIMEZONE_OFFSET;

    _loaded = true;
}

// =============================================================================
// Save Configuration
// =============================================================================

bool ConfigManager::save()
{
    DEBUG_PRINTLN(
        "[ConfigManager] Saving configuration..."
    );

    JsonDocument doc;

    // =========================================
    // WiFi
    // =========================================

    JsonObject wifi =
        doc["wifi"]
            .to<JsonObject>();

    wifi["ssid"] =
        _wifiSSID;

    wifi["password"] =
        _wifiPassword;

    // =========================================
    // Security and weather
    // =========================================

    JsonObject security = doc["security"].to<JsonObject>();
    security["web_password"] = _webPassword;
    security["ota_password"] = _otaPassword;

    JsonObject weather =
        doc["weather"]
            .to<JsonObject>();

    weather["city"] =
        _weatherCity;

    // =========================================
    // Display
    // =========================================

    JsonObject display =
        doc["display"]
            .to<JsonObject>();

    display["refresh_interval_minutes"] =
        _refreshIntervalMinutes;

    display["full_refresh_every_n"] =
        _fullRefreshEveryN;

    display["timezone_offset_hours"] =
        _timezoneOffsetHours;

    // =========================================
    // Replace the previous file only after a complete LittleFS write.
    // =========================================

    if (doc.overflowed()) {
        return false;
    }
    constexpr char tempPath[] = CONFIG_FILE_PATH ".tmp";
    File file = FileSystemManager::open(tempPath, "w");
    if (!file) {
        DEBUG_PRINTLN("[ConfigManager] Failed to create temporary config");
        return false;
    }
    const size_t expected = measureJsonPretty(doc);
    const size_t written = serializeJsonPretty(doc, file);
    file.close();

    File check = FileSystemManager::open(tempPath, "r");
    const bool complete = check && written == expected && check.size() == expected;
    check.close();
    if (!complete || !FileSystemManager::fs().rename(tempPath, CONFIG_FILE_PATH)) {
        FileSystemManager::remove(tempPath);
        DEBUG_PRINTLN("[ConfigManager] Failed to save configuration");
        return false;
    }
    DEBUG_PRINTLN("[ConfigManager] Configuration saved successfully");
    return true;
}

// =============================================================================
// Setters
// =============================================================================

void ConfigManager::setWiFiCredentials(
    const String& ssid,
    const String& password
)
{
    _wifiSSID = ssid;

    _wifiPassword = password;
}

void ConfigManager::setWeatherCity(
    const String& city
)
{
    _weatherCity = city;
}

void ConfigManager::setRefreshInterval(
    int minutes
)
{
    _refreshIntervalMinutes =
        minutes;
}

void ConfigManager::setFullRefreshEveryN(
    int count
)
{
    _fullRefreshEveryN =
        count;
}

void ConfigManager::setTimezoneOffset(
    int hours
)
{
    _timezoneOffsetHours =
        hours;
}

// =============================================================================
// Validation
// =============================================================================

bool ConfigManager::isValid() const
{
    return hasWiFiCredentials();
}

bool ConfigManager::hasWiFiCredentials() const
{
    return
        _wifiSSID.length() > 0 &&
        _wifiPassword.length() > 0;
}
