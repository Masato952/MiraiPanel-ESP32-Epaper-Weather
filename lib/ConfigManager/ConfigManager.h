#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <ArduinoJson.h>

#include <SharedConfig.h>

#include "FileSystemManager.h"

/**
 * ConfigManager
 *
 * Handles application configuration.
 */
class ConfigManager
{
public:

    // =========================================
    // Constructor
    // =========================================

    ConfigManager();

    // =========================================
    // Load / Save
    // =========================================

    bool load();

    void loadDefaults();

    bool save();

    // =========================================
    // WiFi
    // =========================================

    const String& getWiFiSSID() const
    {
        return _wifiSSID;
    }

    const String& getWiFiPassword() const
    {
        return _wifiPassword;
    }

    // =========================================
    // Security and weather
    // =========================================

    const String& getWebPassword() const { return _webPassword; }
    const String& getOTAPassword() const { return _otaPassword; }

    const String& getWeatherCity() const
    {
        return _weatherCity;
    }

    // =========================================
    // Display
    // =========================================

    int getRefreshInterval() const
    {
        return _refreshIntervalMinutes;
    }

    int getFullRefreshEveryN() const
    {
        return _fullRefreshEveryN;
    }

    int getTimezoneOffset() const
    {
        return _timezoneOffsetHours;
    }

    // =========================================
    // Setters
    // =========================================

    void setWiFiCredentials(
        const String& ssid,
        const String& password
    );

    void setWeatherCity(
        const String& city
    );

    void setRefreshInterval(
        int minutes
    );

    void setFullRefreshEveryN(
        int count
    );

    void setTimezoneOffset(
        int hours
    );

    // =========================================
    // Validation
    // =========================================

    bool isValid() const;

    bool hasWiFiCredentials() const;


private:

    // =========================================
    // WiFi
    // =========================================

    String _wifiSSID;

    String _wifiPassword;
    String _webPassword;
    String _otaPassword;

    // =========================================
    // Weather
    // =========================================

    String _weatherCity;

    // =========================================
    // Display
    // =========================================

    int _refreshIntervalMinutes;

    int _fullRefreshEveryN;

    int _timezoneOffsetHours;

    // =========================================
    // State
    // =========================================

    bool _loaded;
};

#endif // CONFIG_MANAGER_H
