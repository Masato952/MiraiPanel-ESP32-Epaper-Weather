#include "WifiLink.h"

#include "AppLog.h"

#include <WiFi.h>

static constexpr unsigned long RetryMs = 60 * 1000UL;

void WifiLink::begin(const String& name, const String& password)
{
    _name = name;
    _password = password;
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    attempt();
}

void WifiLink::attempt()
{
    _attemptedAt = millis();
    if (_name.isEmpty())
    {
        AppLog::line("[WiFi] No network name configured");
        return;
    }
    AppLog::line("[WiFi] Connecting");
    WiFi.begin(_name.c_str(), _password.c_str());
}

bool WifiLink::waitUntilUp(unsigned long timeoutMs) const
{
    for (const unsigned long start = millis(); millis() - start < timeoutMs; delay(200))
        if (isUp()) return true;
    return isUp();
}

void WifiLink::shareRadio(bool shared)
{
    WiFi.setAutoReconnect(!shared);
    if (shared) WiFi.disconnect();
}

void WifiLink::stayAwake()
{
    WiFi.setSleep(false);
}

WifiLink::Event WifiLink::poll()
{
    const bool up = isUp();
    if (up != _reportedUp)
    {
        _reportedUp = up;
        if (up)
        {
            AppLog::line("[WiFi] Up, %s, %s",
                WiFi.localIP().toString().c_str(), signalText().c_str());
            return Event::Up;
        }
        AppLog::line("[WiFi] Down");
        _attemptedAt = millis();
        return Event::Down;
    }

    if (!up && !_name.isEmpty() && millis() - _attemptedAt >= RetryMs)
    {
        WiFi.disconnect(); // drop any attempt still in progress
        attempt();
    }
    return Event::None;
}

bool WifiLink::isUp() const
{
    return WiFi.status() == WL_CONNECTED;
}

String WifiLink::address() const
{
    return isUp() ? WiFi.localIP().toString() : String();
}

String WifiLink::signalText() const
{
    return isUp() ? "WiFi:" + String(WiFi.RSSI()) + "dBm" : String("WiFi:OFF");
}
