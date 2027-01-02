#include "AppLog.h"
#include "FileSystemManager.h"
#include "OtaUpdate.h"
#include "Panel.h"
#include "Settings.h"
#include "Version.h"
#include "WeatherModule.h"
#include "WeatherRenderer.h"
#include "WebConsole.h"
#include "WifiLink.h"

static Settings settings;
static Panel panel;
static WifiLink wifi;
static WeatherModule weather;
static WeatherRenderer renderer;
static WebConsole web(settings, panel);

static bool servicesRunning = false;
static bool forecastCurrent = false;
static unsigned long refreshedAt = 0;

// Fetches the forecast if possible and always redraws the screen.
static void refreshScreen()
{
    static int partialsLeft = 0;

    forecastCurrent = wifi.isUp() && weather.update(settings.city);
    renderer.render(panel, weather.data(), wifi.signalText());

    const bool full = partialsLeft <= 0;
    partialsLeft = full ? settings.fullRefreshEvery - 1 : partialsLeft - 1;
    panel.show(full);
    refreshedAt = millis();
}

// These need a network, so they start with the first connection.
static void startServices()
{
    if (servicesRunning) return;
    servicesRunning = true;

    configTime(settings.utcOffsetHours * 3600, 0, "ntp.nict.jp", "pool.ntp.org");
    if (settings.webEnabled()) web.begin();
    if (settings.otaEnabled()) OtaUpdate::begin(settings.otaPassword);
}

void setup()
{
    Serial.begin(115200);
    delay(3000); // time to open the serial monitor
    AppLog::line("[System] MiraiPanel %s", MIRAI_VERSION);

    panel.begin();
    FileSystemManager::begin(true);
    settings.load();

    // Without a connection, show an empty forecast and let loop() recover.
    wifi.begin(settings.wifiName, settings.wifiPassword);
    if (!wifi.waitUntilUp(30000))
    {
        AppLog::line("[WiFi] Not connected yet; retrying in the background");
        refreshScreen();
    }
}

void loop()
{
    if (wifi.poll() == WifiLink::Event::Up)
    {
        startServices();
        // After a short dropout the screen is still right; spare the panel.
        if (!forecastCurrent) refreshScreen();
    }

    OtaUpdate::poll();
    web.poll();

    const unsigned long interval = max(1, settings.refreshMinutes) * 60000UL;
    if (web.takeSettingsChanged() || millis() - refreshedAt >= interval)
        refreshScreen();

    delay(20);
}
